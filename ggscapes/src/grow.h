// grow.h - models that are grown from knobs instead of being drawn: trees, conifers, palms, small plants, rocks, crystals, mushrooms
// and columns. The name of such a model is its whole recipe, so whatever remembers a model by name (files, undo, set pieces) can bring
// it back exactly. Its triangles are only kept while something needs them and are grown again when they are asked for.
#pragma once
#include "plants.h"
#include "earth.h"
#include <array>
#include <chrono>
#include <deque>
#include <functional>
#include <map>
#include <mutex>

namespace grow {
typedef plants::Mold Mold;
struct Knob {
    const char* name;
    float lo, hi, step;
    const char* group;        // a heading above it, or 0
    const char* const* words; // names instead of numbers, or 0
};
static const int MAXK = 23;
struct Made {
    int kind;
    u32 seed;
    float v[MAXK];
    vec3 c[3];
};
struct Kind {
    const char *id, *name, *about;
    const Knob* k;
    int n;
    const char* colors[3];
    void (*make)(const Made& q, Mold& m, bool fine); // fine: seen from nearby. The same shape either way
};
struct Rng {
    u32 s;
    Rng(u32 q, int more = 0) { s = hash2((int)q, more, 0x3C6EF372u) | 1; }
    float operator()() { return rnd01(s); }
    float operator()(float a, float b) { return a + (b - a) * rnd01(s); }
    vec3 dir() {
        float y = (*this)(-1, 1), a = (*this)(0, 2 * PI), k = sqrtf(tmax(0.0f, 1 - y * y));
        return V(cosf(a) * k, y, sinf(a) * k);
    }
};
static float spot(int x, int y, int z, u32 s) { return (hash2(x + z * 7919, y - z * 10473, s) >> 8) / 16777216.0f; }
static float noise(vec3 p, u32 s) { // 0 to 1
    int x = (int)floorf(p.x), y = (int)floorf(p.y), z = (int)floorf(p.z);
    float a = smooth(0, 1, p.x - x), b = smooth(0, 1, p.y - y), c = smooth(0, 1, p.z - z), o[2];
    for (int k = 0; k < 2; k++) o[k] = lerpf(lerpf(spot(x, y, z + k, s), spot(x + 1, y, z + k, s), a), lerpf(spot(x, y + 1, z + k, s), spot(x + 1, y + 1, z + k, s), a), b);
    return lerpf(o[0], o[1], c);
}
static vec3 round_(float a) { return V(cosf(a), 0, sinf(a)); }
static const float GOLD = 2.399963f;
static const vec3 UP = { 0, 1, 0 };
// A function for the length of a call. The tools that ask for a shape or a color take one of these, so that each tool is compiled once and
// not again for everything that is made with it: that is half a megabyte
template <class S> struct Fun;
template <class R, class... A> struct Fun<R(A...)> {
    const void* o;
    R (*f)(const void*, A...);
    template <class F> Fun(const F& g) : o(&g), f([](const void* p, A... a) -> R { return (*(const F*)p)(a...); }) {}
    R operator()(A... a) const { return f(o, a...); }
};
typedef Fun<vec3(float, float)> Skin;               // where it is, or a color, at (u, v)
typedef Fun<vec3(float, float, vec3, vec3)> Dye;    // the color at (u, v), at this place, looking that way

// ---- a tree. Points of light fill the shape of the crown; every bit of branch grows toward the light that is nearest to it, and light
// that has been reached is used up. Forks, bare insides and crowded twigs all come out of that. Branches are as thick as what they carry
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast: there is a great deal of this, and each of it runs once for a model
#pragma optimize("gs", on)
#endif
static const char* const CROWNS[] = { "ball", "egg", "cone", "umbrella", "column", "separate heads" };
static const char* const LEAVES[] = { "none", "clumps", "flat pads", "single leaves", "hanging strands" };
static const Knob TREE[] = {
    { "height, m", 1, 45, .1f, 0, 0 },
    { "crown width", .1f, 2, .01f, "crown", 0 },
    { "bare trunk", 0, .85f, .01f, 0, 0 },
    { "crown shape", 0, 5, 1, 0, CROWNS },
    { "branches", 20, 600, 5, "branches", 0 },
    { "fine twigs", 0, 1, .01f, 0, 0 },
    { "thickness", .3f, 4, .01f, 0, 0 },
    { "hang down", -1, 1, .01f, 0, 0 },
    { "crooked", 0, 1, .01f, 0, 0 },
    { "trunks", 1, 6, 1, 0, 0 },
    { "roots", 0, 1, .01f, 0, 0 },
    { "lean", 0, 1, .01f, 0, 0 },
    { "blown by wind", 0, 1, .01f, 0, 0 },
    { "leaves", 0, 4, 1, "leaves", LEAVES },
    { "how many", 0, 1, .01f, 0, 0 },
    { "leaf size", .2f, 3, .01f, 0, 0 },
    { "second color", 0, 1, .01f, 0, 0 },
};
struct Twig {
    vec3 p, dir;
    int up, nk, main;
    vec3 kid[4];
    float r;
};
static void tree(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    const float H = v[0], R = H * v[1] * .5f, y0 = H * v[2], twig = v[5], pull = v[7], bent = v[8], roots = v[10], lean = v[11], wind = v[12];
    const int shape = (int)(v[3] + .5f), want = (int)v[4], trunks = (int)(v[9] + .5f), kind = (int)(v[13] + .5f);
    Rng r(q.seed);
    std::vector<vec3> light;
    vec3 heads[6];
    float headR[6];
    for (int i = 0; i < 6; i++) {
        heads[i] = round_(i * GOLD + r(0, 1)) * (R * (i ? r(.45f, .8f) : .1f)) + UP * lerpf(y0, H, i ? r(.2f, .75f) : .8f);
        headR[i] = tmin(R, (H - y0) * .5f) * r(.32f, .5f);
    }
    for (int tries = 0; (int)light.size() < want && tries < want * 40; tries++) {
        float t = r(), w, a = r(0, 2 * PI), k = sqrtf(r()), y;
        vec3 p;
        if (shape == 5) {
            int h = tmin(5, (int)(r() * 6));
            p = heads[h] + r.dir() * (headR[h] * powf(r(), .33f));
        } else {
            if (shape == 0) w = sqrtf(tmax(0.0f, 1 - (2 * t - 1) * (2 * t - 1)));
            else if (shape == 1) w = powf(tmax(0.0f, sinf(PI * powf(t, .65f))), .75f);
            else if (shape == 2) w = 1.04f - t;
            else if (shape == 3) w = t < .62f ? .25f * t : sqrtf(tmax(0.0f, 1 - powf((t - .74f) / .27f, 2)));
            else w = powf(tmax(0.0f, 1 - powf(fabsf(2 * t - 1), 6)), .5f);
            if (r() > w * w + (shape == 3 ? .02f : 0)) continue;
            y = lerpf(y0, H, t);
            p = round_(a) * (R * w * k) + UP * y;
        }
        float t2 = clampf(p.y / H, 0, 1.2f);
        if (wind > 0) p.x = p.x * (p.x < 0 ? 1 - .75f * wind : 1 + .25f * wind) + wind * H * .34f * t2 * t2;
        p.x += lean * H * .45f * t2;
        p.y = tmax(p.y, H * .05f);
        light.push_back(p);
    }
    const float S = tmin(H, tmax(R * 2.6f, H * .40f)), D = S * lerpf(.052f, .027f, twig), reached = D * lerpf(3.0f, 2.0f, twig); // a slim crown takes shorter steps
    std::vector<Twig> n;
    auto add = [&](vec3 p, vec3 d, int up) {
        Twig t;
        t.p = p;
        t.dir = d;
        t.up = up;
        t.nk = 0;
        t.main = -1;
        t.r = 0;
        if (up >= 0 && n[up].nk < 4) n[up].kid[n[up].nk++] = p;
        n.push_back(t);
        return (int)n.size() - 1;
    };
    for (int k = 0; k < trunks; k++) { // up to where the crown starts
        vec3 out = round_(k * GOLD + q.seed % 7) * (trunks > 1 ? 1.0f : 0.0f);
        int at = add(out * (H * .02f) + UP * (-.03f * H), UP, -1);
        vec3 d = norm(UP + out * .35f + V(lean * .45f, 0, 0));
        for (int i = 0; i < 60 && n[at].p.y < tmax(y0, D * 1.5f); i++) {
            d = norm(d + r.dir() * (bent * .55f) + UP * .12f + V(lean * .05f + wind * .05f, 0, 0));
            at = add(n[at].p + d * D, d, at);
        }
    }
    std::vector<int> who(light.size(), 0);
    std::vector<float> dist(light.size(), 1e30f);
    size_t seen = 0;
    std::vector<vec3> sum;
    std::vector<int> cnt;
    for (int turn = 0; turn < 120 && n.size() < 2600; turn++) {
        for (; seen < n.size(); seen++)
            for (size_t i = 0; i < light.size(); i++) {
                vec3 d = light[i] - n[seen].p;
                float k = dot(d, d);
                if (k < dist[i]) dist[i] = k, who[i] = (int)seen;
            }
        for (size_t i = light.size(); i-- > 0;)
            if (dist[i] < reached * reached) {
                light[i] = light.back();
                dist[i] = dist.back();
                who[i] = who.back();
                light.pop_back();
                dist.pop_back();
                who.pop_back();
            }
        if (light.empty()) break;
        sum.assign(n.size(), V(0, 0, 0));
        cnt.assign(n.size(), 0);
        for (size_t i = 0; i < light.size(); i++) sum[who[i]] += norm(light[i] - n[who[i]].p), cnt[who[i]]++;
        size_t was = n.size();
        for (size_t i = 0; i < was; i++) {
            if (!cnt[i] || n[i].nk >= 4) continue;
            vec3 d = norm(norm(sum[i]) + n[i].dir * .45f + UP * (-pull * .55f) + r.dir() * (bent * .8f)), p = n[i].p + d * D;
            p.y = tmax(p.y, H * .03f);
            bool have = false;
            for (int k = 0; k < n[i].nk; k++) have = have || len(p - n[i].kid[k]) < D * .4f;
            if (!have) add(p, d, (int)i);
        }
        if (n.size() == was) break;
    }
    const float E = 2.25f; // what goes into a fork comes out of it
    std::vector<float> most(n.size(), 0);
    for (size_t i = n.size(); i-- > 0;) {
        n[i].r = n[i].r > 0 ? n[i].r : 1;
        int u = n[i].up;
        if (u < 0) continue;
        n[u].r += n[i].r;
        if (n[i].r > most[u]) most[u] = n[i].r, n[u].main = (int)i;
    }
    float top = 0;
    for (Twig& t : n) t.r = powf(t.r, 1 / E), top = tmax(top, t.r);
    const float RT = H * .024f * v[6] * (trunks > 1 ? .8f : 1);
    for (Twig& t : n) t.r = tmax(RT * t.r / top, H * .0012f);
    for (int pass = 0; pass < 2; pass++) { // take the elbows out
        std::vector<vec3> was(n.size());
        for (size_t i = 0; i < n.size(); i++) was[i] = n[i].p;
        for (size_t i = 0; i < n.size(); i++)
            if (n[i].up >= 0 && n[i].main >= 0) n[i].p = was[i] * .5f + (was[n[i].up] + was[n[i].main]) * .25f;
    }
    for (size_t i = 0; i < n.size(); i++) {
        const Twig& t = n[i];
        if (t.up < 0 || (!fine && t.r < RT * (kind ? .25f : .17f))) continue;
        const Twig& u = n[t.up];
        float ra = u.main == (int)i ? u.r : tmin(u.r, t.r * 1.3f);
        if (u.up < 0) ra *= 1.3f + .5f * roots;
        int sides = fine ? (t.r > RT * .4f ? 9 : t.r > RT * .14f ? 6 : t.r > RT * .05f ? 4 : 3) : t.r > RT * .4f ? 5 : 3;
        m.tube(u.p - norm(t.p - u.p) * (ra * .25f), t.p, ra, t.r, sides, q.c[0] * (.84f + .28f * spot((int)i, 3, 0, q.seed)), false);
    }
    if (roots > .01f)
        for (int k = 0; k < trunks; k++) {
            vec3 foot = V(0, 0, 0);
            int found = 0;
            for (const Twig& t : n)
                if (t.up < 0 && found++ == k) foot = V(t.p.x, 0, t.p.z);
            int num = 4 + (int)(roots * 5);
            for (int i = 0; i < num; i++) {
                float a = i * 2 * PI / num + r(-.3f, .3f), L = H * (.05f + .13f * roots) * r(.7f, 1.3f), rr = RT * r(.4f, .65f);
                vec3 d = round_(a), e = foot + d * (L * .55f) + UP * (rr * .5f), z = foot + round_(a + r(-.5f, .5f)) * L - UP * (rr * 1.5f);
                m.tube(foot + d * (RT * .5f) + UP * (H * (.02f + .05f * roots)), e, rr * 1.2f, rr * .8f, fine ? 6 : 3, q.c[0] * r(.8f, 1), false);
                m.tube(e, z, rr * .8f, rr * .3f, fine ? 5 : 3, q.c[0] * r(.8f, 1), false);
            }
        }
    if (!kind || v[14] <= 0) return;
    std::vector<int> ends; // twigs that carry leaves, the very tips first
    for (size_t i = 0; i < n.size(); i++)
        if (n[i].main < 0 && n[i].up >= 0) ends.push_back((int)i);
    size_t tips = ends.size();
    if (kind != 4)
        for (size_t i = 0; i < n.size(); i++)
            if (n[i].main >= 0 && n[i].up >= 0 && n[i].r < RT * .24f && n[i].p.y > y0 * .9f) ends.push_back((int)i);
    if (ends.empty()) return;
    auto shade = [&](vec3 p) {
        float t = clampf((p.y - y0) / tmax(H - y0, .1f), 0, 1), o = clampf(sqrtf(p.x * p.x + p.z * p.z) / tmax(R, .1f), 0, 1);
        return mix(q.c[1], q.c[2], v[16] * r()) * (lerpf(.66f, 1.08f, t * .7f + o * .3f) * r(.9f, 1.1f));
    };
    const float amount = v[14], ls = v[15];
    if (kind <= 2 || (kind == 3 && !fine)) { // seen from afar, single leaves are clumps too
        float s = H * (kind == 3 ? .05f + .03f * amount : kind == 1 ? .088f : .068f) * (kind == 3 ? 1 : ls) * (fine ? 1.0f : 1.25f), apart = s * (kind == 2 ? 1.15f : .72f);
        std::vector<vec3> put;
        int cap = fine ? 150 : 46;
        for (int e : ends) {
            vec3 p = n[e].p;
            bool close = false;
            for (vec3 o : put) close = close || len(o - p) < apart;
            if (close || (int)put.size() >= cap) continue;
            float roll = r(), k = r(.75f, 1.2f);
            put.push_back(p);
            if (roll > .15f + amount * .9f) continue;
            vec3 size = kind == 2 ? V(1.5f, .42f, 1.5f) : V(1, .78f, 1);
            m.ball(p, size * (s * k), fine ? 7 : 5, fine ? 5 : 3, shade(p), .27f, q.seed + (u32)e, .22f);
        }
    } else if (kind == 3) {
        int all = (int)(2600 * amount), each = tmax(1, all / (int)ends.size());
        float skip = tmin(1.0f, all / (float)ends.size());
        for (int e : ends) {
            if (r() > skip) continue;
            for (int i = 0; i < each; i++) {
                vec3 d = norm(r.dir() + n[e].dir * .6f - UP * .25f), a = n[e].p + r.dir() * (H * .03f * r());
                float L = H * .032f * ls * r(.7f, 1.3f);
                m.leaf(a, a + d * (L * .5f) + UP * (L * .08f), a + d * L - UP * (L * .15f), L * .32f, shade(a));
            }
        }
    } else {
        int all = (int)((fine ? 420 : 110) * amount), each = tmax(1, all / tmax(1, (int)tips));
        float skip = tmin(1.0f, all / (float)tmax(1, (int)tips));
        for (size_t t = 0; t < tips; t++) {
            if (r() > skip) continue;
            for (int i = 0; i < each; i++) {
                vec3 p = n[ends[t]].p + r.dir() * (D * .7f), out = norm(V(p.x, 0, p.z) + r.dir() * .2f) * .3f, col = shade(p);
                float L = tmin(H * .24f * ls * r(.6f, 1.3f), p.y - H * .03f), w = H * (fine ? .007f : .02f);
                if (L <= 0) continue;
                int seg = fine ? 4 : 1;
                vec3 s = norm(cross(out, UP));
                for (int k = 0; k < seg; k++) {
                    vec3 a = p + out * (L * .22f * sqrtf((float)k / seg)) - UP * (L * k / seg), b = p + out * (L * .22f * sqrtf((k + 1.0f) / seg)) - UP * (L * (k + 1) / seg);
                    float w0 = w * (1 - .6f * k / seg), w1 = w * (1 - .6f * (k + 1) / seg);
                    m.quad(a - s * w0, a + s * w0, b + s * w1, b - s * w1, col, out);
                    if (fine)
                        for (int g = -1; g <= 1; g += 2) m.tri(a, b, mix(a, b, .8f) + (s * (float)g + out) * (w * 2.8f), col * 1.06f, UP);
                }
            }
        }
    }
}

// ---- conifers: layer upon layer of branches round one stem
static const Knob FIR[] = {
    { "height, m", 1, 60, .1f, 0, 0 },
    { "width", .06f, 1, .01f, 0, 0 },
    { "bare trunk", 0, .8f, .01f, 0, 0 },
    { "lean", 0, 1, .01f, 0, 0 },
    { "thickness", .3f, 4, .01f, 0, 0 },
    { "layers", 3, 34, 1, "branches", 0 },
    { "in each layer", 3, 12, 1, 0, 0 },
    { "hang down", -.8f, 1.4f, .01f, 0, 0 },
    { "tips curl up", 0, 1.5f, .01f, 0, 0 },
    { "bulge", .4f, 2.5f, .01f, 0, 0 },
    { "full needles", .2f, 2.5f, .01f, 0, 0 },
    { "ragged", 0, 1, .01f, 0, 0 },
    { "dead branches", 0, 1, .01f, 0, 0 },
    { "snow", 0, 1, .01f, 0, 0 },
};
static void fir(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    const float H = v[0], W = H * v[1] * .5f, bare = v[2], RT = H * .016f * v[4], rag = v[11], snow = v[13];
    Rng r(q.seed);
    auto stem = [&](float t) { return V(v[3] * H * .3f * t * t, H * t, 0); };
    for (int i = 0; i < 4; i++) {
        float a = i / 4.0f, b = (i + 1) / 4.0f;
        m.tube(stem(a) - UP * (i ? 0 : .03f * H), stem(b), RT * (i ? 1.02f - a : 1.35f), RT * (1.02f - b), fine ? 8 : 4, q.c[0] * r(.9f, 1.05f), false);
    }
    int layers = (int)v[5], each = (int)v[6];
    auto wide = [&](float t) { return W * powf(1 - t, 1 / v[9]) + H * .012f; };
    if (!fine) {
        int L = tmin(layers, 7);
        for (int i = 0; i < L; i++) {
            float t = i / (float)L, y = lerpf(bare, 1, t), h = (1 - bare) / L * 1.9f, w = wide(t) * (1 - rag * .3f) * .92f;
            vec3 c = mix(q.c[1], q.c[2], snow * .8f) * lerpf(.78f, 1.06f, t);
            m.tube(stem(y) - UP * (w * .5f * v[7]), stem(tmin(1.02f, y + h)), w, W * .04f, 6, c, false);
        }
        return;
    }
    for (int i = 0; i < layers; i++) {
        float t = 1 - powf(1 - clampf((i + r(-.25f, .25f) * (i > 0)) / (float)layers, 0, 1), 1.6f), L0 = wide(clampf(t, 0, 1));
        vec3 o = stem(clampf(lerpf(bare, .985f, t), 0, 1));
        for (int b = 0; b < each; b++) {
            if (r() < rag * .22f) continue;
            float a = i * GOLD + b * 2 * PI / each + r(-.2f, .2f), L = L0 * (1 - rag * .65f * r()) * r(.92f, 1.06f), w = L * .26f * v[10] * sqrtf(7.0f / each) * lerpf(1, 1.9f, t * t);
            vec3 d = round_(a), s = V(-d.z, 0, d.x);
            auto at = [&](float k) { return o + d * (L * k) + UP * (L * (-v[7] * .62f * k + v[8] * .45f * k * k)); };
            static const float K[4] = { 0, .36f, .72f, 1 }, F[4] = { .12f, 1, .72f, .03f };
            vec3 base = q.c[1] * (lerpf(.80f, 1.10f, t) * r(.88f, 1.12f));
            for (int k = 0; k < 3; k++) {
                vec3 p0 = at(K[k]), p1 = at(K[k + 1]), col = mix(base * (.72f + .17f * k), q.c[2], clampf(snow * 1.35f - r() * .45f, 0, 1) * (k ? 1.0f : .5f));
                for (int g = -1; g <= 1; g += 2) {
                    vec3 e0 = p0 + s * (g * w * F[k]) - UP * (w * F[k] * .38f), e1 = p1 + s * (g * w * F[k + 1]) - UP * (w * F[k + 1] * .38f);
                    m.quad(p0, p1, e1, e0, col * (g > 0 ? 1.0f : .93f), UP);
                    if (k) m.tri(p0, p0 + d * (L * .18f), p0 + s * (g * w * 1.55f * F[k]) + d * (L * .24f) - UP * (w * .55f), col * .9f, UP);
                }
            }
        }
    }
    int dead = (int)(v[12] * 16);
    for (int i = 0; i < dead; i++) {
        float t = r(.12f, tmax(bare, .2f) + .05f);
        vec3 o = stem(t), d = round_(i * GOLD);
        m.tube(o, o + d * (W * r(.25f, .7f)) + UP * (W * r(-.2f, .15f)), RT * .22f, RT * .05f, 3, q.c[0] * .8f, false);
    }
}

// ---- palms and tree ferns
static const char* const FRONDS[] = { "feathers", "fans" };
static const Knob PALM[] = {
    { "height, m", .2f, 30, .1f, 0, 0 },
    { "curve", 0, 1, .01f, 0, 0 },
    { "thickness", .3f, 5, .01f, 0, 0 },
    { "swollen foot", 0, 1.5f, .01f, 0, 0 },
    { "crown of", 0, 1, 1, "fronds", FRONDS },
    { "how many", 3, 40, 1, 0, 0 },
    { "length, m", .3f, 8, .05f, 0, 0 },
    { "droop", 0, 1.6f, .01f, 0, 0 },
    { "upright", -.6f, 1.2f, .01f, 0, 0 },
    { "leaflets", .2f, 2.5f, .01f, 0, 0 },
    { "dead ones", 0, 1, .01f, 0, 0 },
    { "fruit", 0, 16, 1, 0, 0 },
};
static void palm(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    const float H = v[0], RT = (.09f + H * .012f) * v[2], L0 = v[6];
    const bool fans = v[4] > .5f;
    Rng r(q.seed);
    float turn = r(0, 2 * PI);
    auto stem = [&](float t) { return round_(turn) * (H * .5f * v[1] * t * t) + round_(turn + 1.6f) * (H * .05f * v[1] * sinf(t * 5)) + UP * (H * t); };
    int rings = fine ? tmax(4, tmin(26, (int)(H * 2))) : 3;
    for (int i = 0; i < rings; i++) {
        float a = i / (float)rings, b = (i + 1) / (float)rings, k = 1 - .35f * a + v[3] * powf(1 - a, 4), k1 = 1 - .35f * b + v[3] * powf(1 - b, 4);
        m.tube(stem(a) - UP * (i ? 0 : .3f), stem(b), RT * k, RT * k1 * (fine ? 1.13f : 1), fine ? 8 : 4, q.c[0] * (i & 1 ? .86f : 1.0f) * r(.94f, 1.05f), false);
    }
    vec3 top = stem(1), ax = norm(top - stem(.92f));
    int num = (int)v[5], step = fine ? 1 : 2;
    for (int i = 0; i < num; i += step) {
        float age = num > 1 ? i / (float)(num - 1) : 0, el = v[8] + lerpf(.55f, -.45f, age) + r(-.12f, .12f), L = L0 * r(.86f, 1.1f);
        vec3 d = round_(i * GOLD + turn), s = V(-d.z, 0, d.x), p = top + ax * (RT * .5f) + d * (RT * .5f), col = q.c[1] * (lerpf(1.12f, .82f, age) * r(.92f, 1.08f));
        int seg = fine ? 8 : 3;
        float w0 = L * .24f * v[9];
        if (fans) {
            float e = el;
            vec3 a = p;
            for (int k = 0; k < 2; k++) {
                vec3 b = a + (d * cosf(e) + UP * sinf(e)) * (L * .27f);
                m.tube(a, b, .022f + L * .006f, .016f + L * .004f, 3, q.c[0], false);
                a = b;
                e -= v[7] * .28f;
            }
            vec3 f = d * cosf(e) + UP * sinf(e), u = cross(s, f);
            int fingers = fine ? 13 : 6;
            for (int k = 0; k < fingers; k++) {
                float an = lerpf(-2.0f, 2.0f, k / (float)(fingers - 1)), l = L * .48f * (1 - .16f * fabsf(an)), hw = 2.1f / fingers * v[9];
                auto dir = [&](float b) { return f * cosf(b) + s * sinf(b); };
                vec3 mid = a + dir(an) * (l * .62f), tip = a + dir(an) * l - UP * (l * .22f * v[7]) + u * 0.0f;
                m.tri(a, mid + (dir(an + 1.57f)) * (l * .62f * hw), mid + UP * (l * .03f), col, UP);
                m.tri(a, mid - (dir(an + 1.57f)) * (l * .62f * hw), mid + UP * (l * .03f), col * .92f, UP);
                m.tri(mid + dir(an + 1.57f) * (l * .62f * hw), tip, mid - dir(an + 1.57f) * (l * .62f * hw), col * .97f, UP);
            }
            continue;
        }
        for (int k = 0; k < seg; k++) {
            float t = k / (float)seg, t1 = (k + 1.0f) / seg;
            vec3 f = d * cosf(el) + UP * sinf(el), b = p + f * (L / seg);
            float w = w0 * powf(sinf(PI * clampf(t * .86f + .12f, 0, 1)), .7f), w1 = w0 * powf(sinf(PI * clampf(t1 * .86f + .12f, 0, 1)), .7f);
            if (fine) {
                float th = (.03f + L * .006f) * (1 - t * .8f);
                m.quad(p - s * th, p + s * th, b + s * th * .8f, b - s * th * .8f, mix(q.c[0], col, .5f), UP);
                for (int g = -1; g <= 1; g += 2)
                    for (int j = 0; j < 2; j++) {
                        vec3 a0 = mix(p, b, j * .5f), a1 = mix(p, b, j * .5f + .42f), tip = a1 + s * (g * w) + f * (w * .55f) - UP * (w * .34f);
                        m.tri(a0, a1, tip, col * (j ? .93f : 1.03f), UP);
                    }
            } else
                for (int g = -1; g <= 1; g += 2) m.quad(p, b, b + s * (g * w1 * .8f) - UP * (w1 * .3f), p + s * (g * w * .8f) - UP * (w * .3f), col * (g > 0 ? 1 : .92f), UP);
            p = b;
            el -= v[7] * 1.5f / seg * (.4f + t * 1.2f);
        }
    }
    int dead = (int)(v[10] * 18) / step;
    for (int i = 0; i < dead; i++) {
        vec3 d = round_(i * GOLD + .7f), s = V(-d.z, 0, d.x), a = top + d * (RT * .8f) - UP * (RT * .4f), b = a + d * (L0 * .13f) - UP * (L0 * .22f), c = b - UP * (L0 * r(.25f, .45f)) - d * (L0 * .05f);
        float w = L0 * .055f;
        vec3 col = q.c[2] * r(.75f, 1.05f);
        m.quad(a - s * w * .4f, a + s * w * .4f, b + s * w, b - s * w, col, d);
        m.tri(b - s * w, b + s * w, c, col * .9f, d);
    }
    int nuts = fine ? (int)v[11] : 0;
    for (int i = 0; i < nuts; i++) m.ball(top + round_(i * GOLD) * (RT * 1.5f) - UP * (.05f + RT * r(.5f, 1.8f)), V(.13f, .15f, .13f) * (.6f + RT), 6, 4, q.c[2] * r(.55f, .8f), 0, 1);
}

// ---- grasses, ferns, leaves and flowers
static const char* const BLADES[] = { "blades", "broad leaves", "fern fronds", "bare stalks" };
static const char* const HEADS[] = { "daisy", "cup", "ear", "bells", "ball" };
static const Knob PLANT[] = {
    { "height, m", .04f, 6, .01f, 0, 0 },
    { "how many", 1, 90, 1, 0, 0 },
    { "heights differ", 0, 1, .01f, 0, 0 },
    { "patch width, m", 0, 5, .01f, 0, 0 },
    { "made of", 0, 3, 1, "leaves", BLADES },
    { "width", .005f, .6f, .001f, 0, 0 },
    { "splayed", 0, 1.4f, .01f, 0, 0 },
    { "bend over", 0, 2.4f, .01f, 0, 0 },
    { "blown by wind", 0, 1, .01f, 0, 0 },
    { "with a flower", 0, 1, .01f, "flowers", 0 },
    { "kind", 0, 4, 1, 0, HEADS },
    { "size", .02f, .7f, .005f, 0, 0 },
    { "petals", 3, 18, 1, 0, 0 },
};
static void bloom(const Made& q, Mold& m, bool fine, vec3 p, vec3 up, float s, Rng& r) {
    int kind = (int)(q.v[10] + .5f), petals = (int)q.v[12];
    vec3 col = q.c[1] * r(.88f, 1.1f), x = norm(cross(up, fabsf(up.x) < .9f ? V(1, 0, 0) : V(0, 0, 1))), z = cross(up, x);
    auto ring = [&](float a) { return x * cosf(a) + z * sinf(a); };
    if (!fine) {
        if (kind == 2) m.tube(p, p + up * (s * 2), s * .3f, 0, 3, col, false);
        else m.ball(p, V(s, s * (kind == 0 ? .3f : .9f), s) * (kind == 4 ? .8f : .7f), 4, 3, col, 0, 1);
        return;
    }
    if (kind == 0) {
        for (int i = 0; i < petals; i++) {
            float a = i * 2 * PI / petals, h = PI / petals * 1.05f;
            vec3 lift = up * (s * .10f), tip = p + ring(a) * s + lift, e0 = p + ring(a - h) * (s * .66f) + lift * .4f, e1 = p + ring(a + h) * (s * .66f) + lift * .4f;
            m.tri(p, e0, tip, col, up);
            m.tri(p, tip, e1, col * .93f, up);
        }
        m.ball(p + up * (s * .07f), V(1, .7f, 1) * (s * .27f), 7, 4, q.c[2], .1f, 3);
    } else if (kind == 1) {
        for (int i = 0; i < petals; i++) {
            float a = i * 2 * PI / petals, h = PI / petals * 1.15f, in = i & 1 ? .88f : 1.0f;
            vec3 e0 = p + ring(a - h) * (s * .52f * in) + up * (s * .62f), e1 = p + ring(a + h) * (s * .52f * in) + up * (s * .62f), tip = p + ring(a) * (s * .40f * in) + up * (s * 1.3f);
            m.tri(p, e0, e1, col * (i & 1 ? .86f : 1), ring(a) + up * -.3f);
            m.tri(e0, tip, e1, col * (i & 1 ? .92f : 1.06f), ring(a));
        }
        m.ball(p + up * (s * .35f), V(1, 2.2f, 1) * (s * .13f), 5, 3, q.c[2], 0, 1);
    } else if (kind == 2) {
        int rows = 7;
        for (int i = 0; i < rows; i++) {
            float t = i / (float)rows, w = s * .34f * (1 - t * .72f);
            vec3 a = p + up * (s * 2.4f * t);
            for (int k = 0; k < 4; k++) {
                vec3 d = ring(k * PI / 2 + i * .8f);
                m.tri(a + d * (w * .3f), a + up * (s * .5f) + d * w, a + up * (s * .16f) + cross(up, d) * (w * .8f), i & 1 ? mix(col, q.c[2], .5f) : col, d);
            }
        }
        m.tube(p, p + up * (s * 2.5f), s * .11f, 0, 4, q.c[2], false);
    } else if (kind == 3) {
        for (int i = 0; i < 5; i++) {
            vec3 d = ring(i * 1.1f), a = p - up * (s * .75f * i) + d * (s * .15f), b = a + d * (s * .5f) + up * (s * .05f), w = V(0, -s * .75f * (1 - i * -.06f), 0);
            m.tube(a, b, s * .03f, s * .03f, 3, q.c[0], false);
            m.tube(b, b + w * .55f, s * .08f, s * .26f, 6, col, false);
            m.tube(b + w * .55f, b + w, s * .26f, s * .36f, 6, mix(col, q.c[2], .35f), false);
        }
    } else
        m.ball(p, V(s, s, s) * .75f, 9, 6, col, .16f, q.seed, .16f);
}
static void plant(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    const float H = v[0], W = H * v[5];
    const int kind = (int)(v[4] + .5f), all = (int)v[1], step = fine || all < 12 ? 1 : 3;
    Rng r(q.seed);
    for (int i = 0; i < all; i++) {
        float a = i * GOLD + r(-.4f, .4f), h = H * (1 - v[2] * .72f * r()), base = v[3] * .5f * sqrtf(r()), tilt = v[6] * r(.25f, 1.0f), bw = r(.8f, 1.15f), has = r(), sh = r(.80f, 1.14f), fs = r(.8f, 1.15f);
        vec3 d = round_(a), o = d * base;
        if (i % step) continue;
        vec3 dd = norm(d + V(v[8] * 2.2f, 0, 0)), s = V(-dd.z, 0, dd.x), p = o - UP * (H * .02f), col = q.c[0] * sh, dir = UP;
        tilt = tilt * (1 - v[8] * .4f) + v[8] * .55f;
        int seg = fine ? (kind == 3 ? 4 : 5) : 2;
        float w = W * bw * (step > 1 ? 1.8f : 1), th = tilt;
        auto prof = [&](float t) { return kind == 0 ? (1 - t) * .9f + .1f * (t < .99f) : kind == 1 ? powf(tmax(0.0f, sinf(PI * clampf(powf(t, .8f), 0, 1))), .8f) + .06f : .08f; };
        for (int k = 0; k < seg; k++) {
            float t = k / (float)seg, t1 = (k + 1.0f) / seg;
            dir = dd * sinf(th) + UP * cosf(th);
            vec3 b = p + dir * (h / seg);
            b.y = tmax(b.y, H * .01f);
            vec3 c = col * lerpf(.70f, 1.1f, t);
            if (kind == 3) m.tube(p, b, W * .35f * (1 - t * .5f), W * .35f * (1 - t1 * .5f), 3, c, false);
            else if (kind == 2) {
                m.tube(p, b, h * .012f * (1 - t * .8f), h * .012f * (1 - t1 * .8f), 3, c * .85f, false);
                int pairs = fine ? 2 : 1;
                for (int g = -1; g <= 1; g += 2)
                    for (int j = 0; j < pairs; j++) {
                        float tt = lerpf(t, t1, j / (float)pairs), l = w * 1.6f * powf(sinf(PI * clampf(tt * .8f + .16f, 0, 1)), .9f);
                        vec3 a0 = mix(p, b, j / (float)pairs), a1 = mix(p, b, (j + .85f) / pairs);
                        m.tri(a0, a1, mix(a0, a1, .7f) + s * (g * l) + dir * (l * .35f) - UP * (l * .16f), c * (j ? 1 : .92f), UP);
                    }
            } else {
                float w0 = w * .5f * prof(t), w1 = w * .5f * prof(t1);
                vec3 lift = cross(s, dir) * (dot(cross(s, dir), UP) < 0 ? -1.0f : 1.0f);
                for (int g = -1; g <= 1; g += 2) m.quad(p, b, b + s * (g * w1) + lift * (w1 * .45f), p + s * (g * w0) + lift * (w0 * .45f), c * (g > 0 ? 1.0f : .90f), V(-dd.x * .2f, 1, -dd.z * .2f));
            }
            p = b;
            th += v[7] / seg * (.5f + t);
        }
        if (has < v[9]) bloom(q, m, fine, p, norm(dir + UP * .4f), H * v[11] * fs * (step > 1 ? 1.5f : 1), r);
    }
}

// ---- rocks: a ball that is pushed into a box, dented, chipped off flat, worn into layers
static const Knob ROCK[] = {
    { "width, m", .1f, 40, .05f, 0, 0 },
    { "height, m", .1f, 60, .05f, 0, 0 },
    { "depth, m", .1f, 40, .05f, 0, 0 },
    { "boxy", 0, 1, .01f, "shape", 0 },
    { "narrow top / foot", -1, 1, .01f, 0, 0 },
    { "lean", 0, 1, .01f, 0, 0 },
    { "lumpy", 0, 1, .01f, 0, 0 },
    { "size of lumps", .3f, 3, .01f, 0, 0 },
    { "chips", 0, 40, 1, 0, 0 },
    { "how deep", 0, 1, .01f, 0, 0 },
    { "layers", 0, 24, 1, "layers", 0 },
    { "worn", 0, 1, .01f, 0, 0 },
    { "moss", 0, 1, .01f, "around it", 0 },
    { "small stones", 0, 20, 1, 0, 0 },
    { "sunk", 0, .8f, .01f, 0, 0 },
};
static const std::vector<vec3>& icoBall(int level) { // three corners to a triangle
    static std::vector<vec3> made[5];
    static std::once_flag once;
    std::call_once(once, [] {
        const float t = 1.618034f;
        const vec3 p[12] = { { -1, t, 0 }, { 1, t, 0 }, { -1, -t, 0 }, { 1, -t, 0 }, { 0, -1, t }, { 0, 1, t }, { 0, -1, -t }, { 0, 1, -t }, { t, 0, -1 }, { t, 0, 1 }, { -t, 0, -1 }, { -t, 0, 1 } };
        static const int F[60] = { 0, 11, 5, 0, 5, 1, 0, 1, 7, 0, 7, 10, 0, 10, 11, 1, 5, 9, 5, 11, 4, 11, 10, 2, 10, 7, 6, 7, 1, 8, 3, 9, 4, 3, 4, 2, 3, 2, 6, 3, 6, 8, 3, 8, 9, 4, 9, 5, 2, 4, 11, 6, 2, 10, 8, 6, 7, 9, 8, 1 };
        for (int i : F) made[0].push_back(norm(p[i]));
        for (int l = 1; l < 5; l++)
            for (size_t i = 0; i < made[l - 1].size(); i += 3) {
                vec3 a = made[l - 1][i], b = made[l - 1][i + 1], c = made[l - 1][i + 2], d = norm(a + b), e = norm(b + c), f = norm(c + a);
                vec3 o[12] = { a, d, f, d, b, e, f, e, c, d, e, f };
                made[l].insert(made[l].end(), o, o + 12);
            }
    });
    return made[level];
}
static void stoneAt(const Made& q, Mold& m, vec3 foot, vec3 size, int level, u32 seed, bool main) {
    const float* v = q.v;
    Rng r(seed);
    struct Cut_ {
        vec3 n;
        float d;
    };
    std::vector<Cut_> cuts;
    int chips = main ? (int)v[8] : tmin(5, (int)v[8]);
    for (int i = 0; i < chips; i++) {
        Cut_ c = { r.dir(), lerpf(.98f, lerpf(.92f, .42f, v[9]), r()) };
        cuts.push_back(c);
    }
    const float thick = tmin(size.x, size.z);
    vec3 off = V(r(0, 50), r(0, 50), r(0, 50));
    auto at = [&](vec3 u) {
        vec3 p = u * lerpf(1, tmin(1.75f, 1 / tmax(fabsf(u.x), tmax(fabsf(u.y), fabsf(u.z)))), v[3]);
        if (v[6] > 0) p = p * (1 + v[6] * 1.1f * (noise(u * (1.4f / v[7]) + off, seed) * .62f + noise(u * (3.3f / v[7]) + off, seed + 1) * .26f + noise(u * (8 / v[7]) + off, seed + 2) * .12f - .5f));
        for (const Cut_& c : cuts) {
            float over = dot(p, c.n) - c.d * lerpf(1, 1.25f, v[3]);
            if (over > 0) p = p - c.n * over;
        }
        float t = clampf(p.y * .5f + .5f, 0, 1), k = v[4] > 0 ? 1 - v[4] * .85f * t : 1 + v[4] * .85f * (1 - t);
        p.x *= k;
        p.z *= k;
        return foot + V(p.x * size.x * .5f + v[5] * .5f * t * size.y,(p.y * .5f + .5f - v[14] * .5f) * size.y, p.z * size.z * .5f);
    };
    const std::vector<vec3>& ball = icoBall(level);
    vec3 mid = foot + UP * (size.y * (.5f - v[14] * .5f));
    for (size_t i = 0; i < ball.size(); i += 3) {
        vec3 a = at(ball[i]), b = at(ball[i + 1]), c = at(ball[i + 2]), g = (a + b + c) * (1 / 3.0f), out = g - mid, n = norm(cross(b - a, c - a));
        if (dot(n, out) < 0) n = -n;
        float t = clampf((g.y - foot.y) / size.y + v[14] * .5f, 0, 1), sh = lerpf(.80f, 1.04f, t) * (.90f + .20f * noise(g * (5 / tmax(thick, .05f)) + off, seed + 3));
        vec3 col = mix(q.c[0], q.c[1], smooth(.55f, .8f, noise(g * (2.5f / tmax(thick, .05f)) + off, seed + 5)) * .6f);
        if (v[12] > 0 && n.y + (noise(g * (4 / tmax(thick, .05f)) + off, seed + 9) - .5f) * .9f > lerpf(1.25f, -.1f, v[12])) col = q.c[2];
        m.tri(a, b, c, col * sh, out);
    }
}
// Layered rock is built up ring by ring, so that every layer has an edge of its own: hard ones stick out over soft ones
static void layered(const Made& q, Mold& m, vec3 size, u32 seed, bool fine) {
    const float* v = q.v;
    Rng r(seed);
    const int bands = (int)v[10], per = tmax(fine ? 3 : 1, (fine ? 26 : 8) / bands), slices = fine ? 26 : 9, chips = (int)v[8];
    vec3 cutN[40], off = V(r(0, 50), r(0, 50), r(0, 50));
    float cutD[40];
    for (int i = 0; i < chips; i++) cutN[i] = r.dir(), cutD[i] = lerpf(.98f, lerpf(.92f, .42f, v[9]), r());
    const float e = lerpf(2.1f, 9, v[3]);
    auto at = [&](int b, int j, int i) {
        float t = (b + j / (float)per) / bands, fr = j / (float)per, a = 2 * PI * (i % slices) / slices, c = cosf(a), s = sinf(a), y = 2 * t - 1;
        float rad = powf(tmax(0.0f, 1 - powf(fabsf(y), e)), 1 / e);
        vec3 u = V(c * rad, y, s * rad);
        float w = rad * lerpf(1, tmin(1.35f, 1 / tmax(fabsf(c), fabsf(s))), v[3]);
        w *= 1 + v[6] * 1.1f * (noise(u * (1.4f / v[7]) + off, seed) * .62f + noise(u * (3.3f / v[7]) + off, seed + 1) * .26f + noise(u * (8 / v[7]) + off, seed + 2) * .12f - .5f);
        vec3 p = V(c * w, y, s * w);
        for (int k = 0; k < chips; k++) { // cut off sideways only: the layers stay level
            float over = dot(p, cutN[k]) - cutD[k] * lerpf(1, 1.25f, v[3]), h = cutN[k].x * cutN[k].x + cutN[k].z * cutN[k].z;
            if (over > 0 && h > .12f) p.x -= cutN[k].x * over / h, p.z -= cutN[k].z * over / h;
        }
        if (p.x * c + p.z * s < 0) p.x = p.z = 0;
        float k = v[4] > 0 ? 1 - v[4] * .85f * t : 1 + v[4] * .85f * (1 - t), n = fabsf(2 * fr - 1);
        k *= 1 + v[11] * (.42f * (spot(b, 1, 0, seed) - .55f) - .13f * n * n * n + .10f * (spot(b, i % slices, 6, seed) - .5f));
        float wave = (noise(V(c * 1.2f, 0, s * 1.2f) + off, seed + 7) - .5f) * size.y / bands * .8f * tmin(1.0f, 4 * t * (1 - t) * 2);
        return V(p.x * k * size.x * .5f + v[5] * .5f * t * size.y, (t - v[14] * .5f) * size.y + wave, p.z * k * size.z * .5f);
    };
    int rows = bands * (per + 1);
    for (int w = 0; w + 1 < rows; w++) {
        int b0 = w / (per + 1), j0 = w % (per + 1), b1 = (w + 1) / (per + 1), j1 = (w + 1) % (per + 1);
        for (int i = 0; i < slices; i++) {
            vec3 a = at(b0, j0, i), b = at(b0, j0, i + 1), c = at(b1, j1, i + 1), d = at(b1, j1, i);
            for (int k = 0; k < 2; k++) {
                vec3 x = a, y = k ? c : d, z = k ? b : c, n = cross(y - x, z - x);
                if (len(n) < 1e-7f * size.x * size.z) continue;
                n = norm(n);
                vec3 g = (x + y + z) * (1 / 3.0f), col = mix(q.c[0], q.c[1], spot(b0, 2, 0, seed)) * (.90f + .20f * spot(i, w, 3, seed));
                if (v[12] > 0 && n.y + (noise(g * (4 / tmax(tmin(size.x, size.z), .05f)) + off, seed + 9) - .5f) * .9f > lerpf(1.25f, -.1f, v[12])) col = q.c[2];
                m.tri(x, y, z, col, n);
            }
        }
    }
}
static void rock(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    Rng r(q.seed, 5);
    if (v[10] >= 1) layered(q, m, V(v[0], v[1], v[2]), hash2((int)q.seed, 1, 5), fine);
    else stoneAt(q, m, V(0, 0, 0), V(v[0], v[1], v[2]), fine ? 3 : 1, hash2((int)q.seed, 1, 5), true);
    float all = tmin((v[0] + v[2]) * .5f, v[1] * 2);
    for (int i = 0; i < (int)v[13]; i++) {
        float a = i * GOLD + r(-.5f, .5f), k = r(.55f, 1.0f), s = all * lerpf(.07f, .30f, r() * r());
        vec3 p = V(cosf(a) * k * (v[0] * .55f + s), 0, sinf(a) * k * (v[2] * .55f + s));
        if (fine || i % 2 == 0) stoneAt(q, m, p, V(s * r(.8f, 1.4f), s * r(.6f, 1), s * r(.8f, 1.4f)), fine ? 1 : 0, hash2((int)q.seed, i + 10, 5), false);
    }
}

// ---- crystals
static const char* const NOYES[] = { "no", "yes" };
static const Knob CRYSTAL[] = {
    { "length, m", .05f, 25, .05f, 0, 0 },
    { "how many", 1, 70, 1, 0, 0 },
    { "thickness", .02f, .6f, .005f, 0, 0 },
    { "sizes differ", 0, 1, .01f, 0, 0 },
    { "splayed", 0, 1.5f, .01f, 0, 0 },
    { "patch width", 0, 3, .01f, 0, 0 },
    { "sides", 3, 9, 1, "one crystal", 0 },
    { "point", .02f, .8f, .01f, 0, 0 },
    { "crooked point", 0, 1, .01f, 0, 0 },
    { "stone at the foot", 0, 1, .01f, 0, 0 },
    { "glows", 0, 1, 1, 0, NOYES },
};
static void crystal(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    Rng r(q.seed);
    int all = (int)v[1], sides = (int)v[6];
    const bool lit = v[10] > .5f;
    for (int i = 0; i < all; i++) {
        float t = all > 1 ? sqrtf(i / (float)all) : 0, L = v[0] * (1 - v[3] * .85f * powf(t, .7f) * r(.6f, 1)), w = L * v[2] * .5f * r(.75f, 1.25f), a = i * GOLD + r(-.4f, .4f), tl = v[4] * t * r(.7f, 1.2f) + r(0, .08f);
        vec3 d = round_(a), dir = norm(d * sinf(tl) + UP * cosf(tl)), o = d * (v[0] * v[5] * .5f * t) - UP * (L * .06f), e = o + dir * (L * (1 - v[7])), x = norm(cross(dir, fabsf(dir.y) < .95f ? UP : V(1, 0, 0))), z = cross(dir, x);
        vec3 apex = o + dir * L + (x * r(-1, 1) + z * r(-1, 1)) * (w * v[8]), col = mix(q.c[0], q.c[1], r() * .4f) * r(.86f, 1.1f);
        float turn = r(0, 2);
        if (!fine && i > 24) continue;
        m.glow = lit;
        for (int k = 0; k < sides; k++) {
            auto rim = [&](int j) {
                float b = turn + 2 * PI * j / sides, g = w * (.82f + .36f * spot(i, j % sides, 4, q.seed));
                return x * (cosf(b) * g) + z * (sinf(b) * g);
            };
            vec3 p = rim(k), n = rim(k + 1), out = p + n;
            float sh = .80f + .30f * spot(i, k, 9, q.seed);
            m.tri(o + p * .8f, o + n * .8f, e + n, col * (sh * .82f), out);
            m.tri(o + p * .8f, e + n, e + p, col * sh, out);
            m.tri(e + p, e + n, apex, mix(col, q.c[1], .55f) * (sh * 1.08f), out + dir * w);
        }
        m.glow = false;
    }
    float f = v[9];
    if (f > .02f) {
        int lumps = fine ? 6 : 3;
        float R = v[0] * (v[5] * .5f + v[2] * 1.2f) * (.6f + f);
        for (int i = 0; i < lumps; i++) m.ball(round_(i * GOLD) * (R * (i ? .6f : 0)) - UP * (R * .05f), V(r(.6f, 1), r(.3f, .5f) * f + .05f, r(.6f, 1)) * R, fine ? 8 : 5, fine ? 5 : 3, q.c[2] * r(.85f, 1.1f), .22f, q.seed + i, .2f);
    }
}

// ---- mushrooms
static const Knob SHROOM[] = {
    { "height, m", .02f, 20, .01f, 0, 0 },
    { "how many", 1, 30, 1, 0, 0 },
    { "heights differ", 0, 1, .01f, 0, 0 },
    { "patch width", 0, 6, .01f, 0, 0 },
    { "stem", .03f, .6f, .005f, 0, 0 },
    { "swollen foot", 0, 2, .01f, 0, 0 },
    { "bend", 0, 1, .01f, 0, 0 },
    { "cap width", .1f, 2.5f, .01f, "cap", 0 },
    { "cap height", .02f, 1.2f, .01f, 0, 0 },
    { "rim down / up", -1, 1, .01f, 0, 0 },
    { "wavy rim", 0, 1, .01f, 0, 0 },
    { "spots", 0, 40, 1, 0, 0 },
    { "ring on the stem", 0, 1, 1, 0, NOYES },
    { "glows", 0, 1, 1, 0, NOYES },
};
static void shroom(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    Rng r(q.seed);
    int all = (int)v[1];
    for (int i = 0; i < all; i++) {
        float h = v[0] * (i ? 1 - v[2] * .85f * r() : 1), a = i * GOLD + r(-.4f, .4f), base = i ? v[0] * v[3] * .5f * sqrtf(r(.08f, 1)) : 0, sw = h * v[4] * .5f, R = h * v[7] * .5f * r(.88f, 1.12f), hc = h * v[8] * .5f, turn = r(0, 6), sh = r(.88f, 1.08f);
        vec3 o = round_(a) * base, d = round_(turn) * (v[6] * h * .45f);
        auto stem = [&](float t) { return o + UP * (h * (t - .03f)) + d * (t * t); };
        int seg = fine ? 5 : 2, n = fine ? 16 : 7, rings = fine ? 6 : 3;
        for (int k = 0; k < seg; k++) {
            float t = k / (float)seg, t1 = (k + 1.0f) / seg;
            m.tube(stem(t), stem(t1), sw * (1 - .25f * t + v[5] * powf(1 - t, 3)), sw * (1 - .25f * t1 + v[5] * powf(1 - t1, 3)), fine ? 8 : 4, q.c[1] * (sh * lerpf(.78f, 1.02f, t)), false);
        }
        vec3 top = stem(1), up = norm(top - stem(.9f)), x = norm(cross(up, V(0, 0, 1))), z = cross(x, up);
        auto at = [&](float s, float an, bool under) {
            float wave = 1 + v[10] * .16f * sinf(an * 3 + turn) * s * s + v[10] * .1f * sinf(an * 7 + turn * 2) * s * s;
            float y = hc * (sqrtf(tmax(0.0f, 1 - s * s * .96f)) - .2f) * (under ? .28f : 1) + hc * v[9] * .9f * powf(s, 5) + (under ? 0 : hc * .12f * (1 - s)) + v[10] * R * .10f * sinf(an * 4 + turn) * s * s * s;
            if (under) y = lerpf(y, hc * .8f * (sqrtf(tmax(0.0f, 1 - s * s * .96f)) - .2f) + hc * v[9] * .9f * powf(s, 5) + v[10] * R * .10f * sinf(an * 4 + turn) * s * s * s, powf(s, 3));
            return top + (x * cosf(an) + z * sinf(an)) * (R * s * wave) + up * y;
        };
        m.glow = v[13] > .5f;
        for (int j = 0; j < rings; j++)
            for (int k = 0; k < n; k++) {
                float s0 = sinf(PI / 2 * j / rings), s1 = sinf(PI / 2 * (j + 1) / rings), a0 = 2 * PI * k / n, a1 = 2 * PI * (k + 1) / n;
                vec3 out = up + (x * cosf(a0) + z * sinf(a0)) * s1, c = q.c[0] * (sh * lerpf(1.06f, .84f, s1) * (k & 1 ? 1 : .97f));
                if (j) m.tri(at(s0, a0, false), at(s0, a1, false), at(s1, a1, false), c, out);
                m.tri(at(s0, a0, false), at(s1, a1, false), at(s1, a0, false), c, out);
            }
        for (int k = 0; k < n * (fine ? 2 : 1); k++) { // gills
            float nn = n * (fine ? 2.0f : 1.0f), a0 = 2 * PI * k / nn, a1 = 2 * PI * (k + 1) / nn, s0 = clampf(sw * .6f / R, .02f, .9f), s1 = lerpf(s0, 1, .55f);
            vec3 c = q.c[1] * (sh * (k & 1 ? .84f : .62f));
            m.quad(at(s0, a0, true), at(s0, a1, true), at(s1, a1, true), at(s1, a0, true), c, -up);
            m.quad(at(s1, a0, true), at(s1, a1, true), at(1, a1, true), at(1, a0, true), c * 1.08f, -up);
        }
        m.glow = false;
        if (!fine) continue;
        int spots = (int)(v[11] * (all > 8 ? .4f : 1));
        for (int k = 0; k < spots; k++) {
            float s = sqrtf((k + .5f) / spots) * .93f, an = k * GOLD + turn, rr = R * r(.05f, .12f);
            m.ball(at(s, an, false), V(rr, rr * .45f, rr), 6, 4, q.c[2] * sh, .1f, 5, .1f);
        }
        if (v[12] > .5f) {
            vec3 c = stem(.72f), c1 = stem(.66f);
            m.tube(c, c1, sw * .9f, sw * 2.1f, 10, q.c[1] * (sh * .95f), false);
        }
    }
}

// ---- columns, whole or in ruins
static const Knob COLUMN[] = {
    { "height, m", .3f, 40, .1f, 0, 0 },
    { "width, m", .1f, 8, .05f, 0, 0 },
    { "sides", 3, 24, 1, 0, 0 },
    { "narrower on top", 0, .8f, .01f, 0, 0 },
    { "grooves", 0, 1, .01f, 0, 0 },
    { "drums", 1, 16, 1, 0, 0 },
    { "foot and head", 0, 1, .01f, 0, 0 },
    { "broken off", 0, 1, .01f, "what time did", 0 },
    { "slipped", 0, 1, .01f, 0, 0 },
    { "lean", 0, 1, .01f, 0, 0 },
    { "worn edges", 0, 1, .01f, 0, 0 },
    { "fallen pieces", 0, 14, 1, 0, 0 },
    { "moss", 0, 1, .01f, 0, 0 },
};
static void column(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    Rng r(q.seed);
    const float H = v[0], W = v[1] * .5f, left_ = H * (1 - v[7] * .8f), head = v[6] * tmin(H * .12f, W * 1.1f);
    const int sides = fine ? (int)v[2] : tmin(7, (int)v[2]), drums = fine ? (int)v[5] : tmin(3, (int)v[5]), pts = v[4] > .01f && fine ? sides * 2 : sides;
    vec3 tip = V(v[9] * .5f, 1, v[9] * .12f);
    auto axis = [&](float y) { return V(tip.x * y, y, tip.z * y); };
    auto col = [&](vec3 p, vec3 n, float sh) {
        vec3 c = mix(q.c[0], q.c[1], smooth(.5f, .85f, noise(p * (1.7f / W), q.seed)) * .75f);
        if (v[12] > 0 && n.y * .6f + noise(p * (1.3f / W), q.seed + 4) > lerpf(1.5f, .35f, v[12])) c = q.c[2];
        return c * sh;
    };
    auto drum = [&](vec3 a, vec3 b, float ra, float rb, float turn, float jag, float shadeK) { // two rings, the sides between them and both ends
        vec3 f = norm(b - a), x = norm(cross(f, fabsf(f.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))), z = cross(x, f);
        std::vector<vec3> lo(pts), hi(pts);
        for (int i = 0; i < pts; i++) {
            float an = turn + 2 * PI * i / pts, g = pts > sides && (i & 1) ? 1 - v[4] * .16f : 1, chip = 1 - v[10] * .22f * spot(i, (int)(a.y * 9), 2, q.seed), chip2 = 1 - v[10] * .22f * spot(i, (int)(a.y * 9), 3, q.seed);
            vec3 d = x * cosf(an) + z * sinf(an);
            lo[i] = a + d * (ra * g * chip);
            hi[i] = b + d * (rb * g * chip2) - f * (jag * spot(i / 2, 7, 1, q.seed));
        }
        for (int i = 0; i < pts; i++) {
            int j = (i + 1) % pts;
            vec3 out = (lo[i] + lo[j]) * .5f - a;
            m.quad(lo[i], lo[j], hi[j], hi[i], col((lo[i] + hi[j]) * .5f, norm(out), shadeK * (pts > sides ? ((i & 1) ? .90f : 1.0f) : 1)), out);
            m.tri(a, lo[i], lo[j], col(a, -f, shadeK * .7f), -f);
            m.tri(b - f * (jag * .5f), hi[i], hi[j], col(hi[i], f, shadeK * 1.05f), f);
        }
    };
    float y0 = 0;
    if (head > .01f) {
        vec3 a = axis(0);
        m.box(V(a.x - W * 1.45f, -.2f, a.z - W * 1.45f), V(a.x + W * 1.45f, head * .45f, a.z + W * 1.45f), q.c[0] * .92f);
        drum(axis(head * .45f), axis(head * .8f), W * 1.3f, W * 1.12f, 0, 0, .97f);
        y0 = head * .8f;
    }
    bool whole = v[7] < .03f;
    float y1 = whole ? H - head : left_;
    for (int i = 0; i < drums; i++) {
        float a = lerpf(y0, y1, i / (float)drums), b = lerpf(y0, y1, (i + 1.0f) / drums), k = 1 - v[3] * a / H, k1 = 1 - v[3] * b / H;
        vec3 off = V(r(-1, 1), 0, r(-1, 1)) * (v[8] * W * .32f * (i > 0));
        drum(axis(a) + off - UP * (i ? 0 : .2f), axis(b) + off, W * k, W * k1, r(-1, 1) * v[8] * .5f, !whole && i == drums - 1 ? tmin(W * 1.3f, (b - a) * .8f) * (.35f + v[7]) : 0, r(.93f, 1.04f));
    }
    if (whole && head > .01f) {
        vec3 a = axis(y1), b = axis(H);
        float k = W * (1 - v[3]);
        drum(a, axis(H - head * .4f), k, k * 1.45f, 0, 0, 1);
        m.box(V(b.x - k * 1.6f, H - head * .4f, b.z - k * 1.6f), V(b.x + k * 1.6f, H, b.z + k * 1.6f), q.c[0] * 1.02f);
    }
    for (int i = 0; i < (int)v[11]; i++) {
        float a = i * GOLD + r(-.4f, .4f), d = W * r(2.2f, 5.5f), l = W * r(.35f, 1.3f), k = r(.35f, .95f) * W * (1 - v[3] * .5f);
        vec3 p = V(cosf(a) * d, k * .55f, sinf(a) * d), f = norm(V(r(-1, 1), r(-.12f, .12f), r(-1, 1)));
        drum(p - f * l, p + f * l, k, k * .96f, r(0, 3), l * .5f, r(.85f, 1));
    }
}

#include "growbuild.h"
#include "growroad.h"
#include "growwire.h"
#include "growmach.h"
#include "growair.h"
#include "growstatue.h"
#include "growwave.h"
#include "growdeep.h"

#define KNOBS(a) a, (int)(sizeof a / sizeof a[0])
static const Kind KINDS[] = {
    { "tree", "tree", "Branches grow toward light that fills the crown, and take it from each other.", KNOBS(TREE), { "bark", "leaves", "more leaves" }, tree },
    { "fir", "conifer", "Layer upon layer of branches round one stem.", KNOBS(FIR), { "bark", "needles", "snow" }, fir },
    { "palm", "palm", "A stem in rings with a crown of fronds.", KNOBS(PALM), { "stem", "fronds", "dead ones, fruit" }, palm },
    { "plant", "small plant", "Grass, ferns, broad leaves and flowers.", KNOBS(PLANT), { "leaves", "petals", "middle" }, plant },
    { "rock", "rock", "A ball pressed into a box, dented, chipped and worn into layers.", KNOBS(ROCK), { "stone", "second stone", "moss" }, rock },
    { "crystal", "crystals", "A cluster, the longest in the middle.", KNOBS(CRYSTAL), { "crystal", "points", "stone" }, crystal },
    { "shroom", "mushrooms", "One, or a whole troop of them.", KNOBS(SHROOM), { "cap", "stem and gills", "spots" }, shroom },
    { "column", "column", "Stacked drums, whole or in ruins.", KNOBS(COLUMN), { "stone", "stains", "moss" }, column },
    { "house", "building", "Floors of windows under a roof, from a hut to a tower block. Broken makes a ruin of it.", KNOBS(HOUSE), { "walls", "roof", "wood and frames" }, house },
    { "tower", "tower", "Rings of stone with windows, and something on top.", KNOBS(TOWER), { "stone", "roof", "stripes, trim" }, tower },
    { "wall", "wall or bridge", "A strip of wall with openings. Bend it round for an arena, arch its back for a bridge.", KNOBS(WALL), { "stone", "other stones", "not used" }, wall },
    { "road", "path or road", "From a deer trail to a highway. The Road tool lays one over the land, the Roads node lets them find their own way.", KNOBS(ROAD), { "surface", "second color", "edges, rails" }, road },
    { "mast", "mast or antenna", "Radio masts, cell towers, relay towers and dishes, held up by wires or by themselves.", KNOBS(MAST), { "metal", "stripes", "antennas" }, mast },
    { "line", "power or phone line", "Poles or pylons with wires between them. The Road tool strings one over the land, the Roads node lets them grow by themselves.", KNOBS(LINE), { "poles", "insulators", "wires" }, line },
    { "vehicle", "vehicle", "A nose, a cab and something behind it, on tires, tracks or rails, with or without trailers. From a farm cart to a freight train.", KNOBS(VEHICLE), { "paint", "load, stripe", "metal" }, vehicle },
    { "machine", "machine", "Something to stand on, a house, an arm and a tool. Diggers, cranes, pumps, drills, turbines, and what nobody has built yet.", KNOBS(MACHINE), { "paint", "arm, tracks, load", "metal" }, machine },
    { "aircraft", "aircraft", "A body, wings, a tail, engines and rotors. Airliners, biplanes, helicopters, drones, and what nobody has flown yet.", KNOBS(AIRCRAFT), { "body", "stripe, tail", "wings, metal" }, aircraft },
    { "balloon", "balloon or airship", "Hot air balloons, blimps, kites, parachutes and lanterns: cloth in strips, and what hangs from it.", KNOBS(BALLOON), { "cloth", "second color", "basket, cabin" }, balloon },
    { "birds", "birds", "One bird, or a flock in a V, a line, a cloud or a circle.", KNOBS(BIRDS), { "body", "wing tips", "beak" }, birds },
    { "cloud", "cloud", "A solid cloud to put where you want one, from a puff to a thunderhead. The ones that fill the sky are under Look, weather.", KNOBS(CLOUD), { "bright side", "dark side", "underneath" }, cloudHeap },
    { "statue", "statue", "Busts, heads, hands and robed figures in marble. Give them sunglasses, cut them into slices, break a piece off.", KNOBS(STATUE), { "marble", "veins, what it wears", "foot, plinth" }, statue },
    { "retro", "old electronics", "Computers, televisions, tapes, synthesizers and an arcade cabinet. Their screens show what you pick.", KNOBS(RETRO), { "case", "color", "second color, light" }, retro },
    { "dream", "dream scenery", "Pools, checkered floors, arches, grid hills, light tunnels, chrome, and a dolphin.", KNOBS(DREAM), { "color", "second color", "third color" }, dream },
    { "neon", "neon sign", "Glass tube bent into a picture or a word, one behind the other if you like.", KNOBS(NEON), { "tube", "second tube", "behind it" }, neon },
    { "parlor", "barber shop", "What stands in a barber shop, and in the lounge behind it.", KNOBS(PARLOR), { "color", "second color", "third color" }, parlor },
    { "speleo", "dripstone and crystals", "What water builds in a cave drop by drop, from soda straws to columns. Crystals, geodes, glow worms and roots too.", KNOBS(SPELEO), { "stone", "second stone", "drops, crystals" }, speleo },
    { "cavegear", "left in a cave", "What miners, painters and animals left behind: props, rails, carts, lamps, bones.", KNOBS(CAVEGEAR), { "wood, stone, bone", "second color", "light, gold, paint" }, caveGear },
    { "coral", "coral and shells", "What sits on a reef: corals, sponges, anemones, starfish, urchins, clams and shells.", KNOBS(CORAL), { "color", "tips, second color", "third color" }, coral },
    { "seaplant", "seaweed", "Kelp as tall as a house, seagrass, and weeds that sway with the water.", KNOBS(SEAPLANT), { "leaves", "tips", "stems, third color" }, seaPlant },
    { "sealife", "sea and cave animals", "Fish, sharks, whales, jellyfish, crabs, bats and more. They move, unless you tell them to stay still.", KNOBS(SEALIFE), { "body", "second color", "third color" }, seaLife },
    { "wreck", "wrecks and divers", "Ships, submarines and airplanes that sank, what was on board, and what went down to look for it.", KNOBS(WRECK), { "color", "second color", "third color" }, wreck },
    { "flower", "flower", "Twenty-one flowers by name, from a snowdrop to a sunflower, one of them or a whole patch.", KNOBS(FLOWER), { "petals", "middle, second color", "leaves" }, flower },
    { "bush", "bush or climber", "Bushes in bloom, hedges, ivy, a rose arch, bamboo, banana, pampas grass and brambles.", KNOBS(BUSH), { "leaves", "flowers, fruit", "wood, second color" }, bush },
    { "cactus", "cactus or succulent", "With ribs, spines and flowers, from living stones to a saguaro.", KNOBS(CACTUS), { "skin", "flowers", "spines, second skin" }, cactus },
    { "litter", "on the ground", "What lies in a wood, from fallen leaves to a rotten log, and what blooms in pots and beds.", KNOBS(LITTER), { "color", "second color", "third color" }, litter },
    { "craft", "spacecraft", "Rockets, probes, stations, freighters and fighters, from an escape pod to a colony ship. Land them or hang them in the sky.", KNOBS(SPACECRAFT), { "hull", "stripes, second color", "metal" }, craft },
    { "moonbase", "space base", "What people put on a moon to live there: domes, rovers, launch pads, somebody in a suit. Hull plates make the skin of a great ship.", KNOBS(MOONBASE), { "walls, suit", "stripes, second color", "metal" }, moonbase },
    { "alien", "asteroid or alien", "Rocks that drift, a gate that somebody left, and what grows, lies or walks about under other suns.", KNOBS(ALIEN), { "color", "second color", "light, third color" }, alien },
    { "industry", "industry", "Refineries, tanks, silos, furnaces, chimneys, warehouses, and what lies about between them.", KNOBS(INDUSTRY), { "walls, steel", "stripes, second color", "metal" }, industry },
    { "energy", "energy", "Everything that makes power or passes it on, from a water wheel to a fusion reactor.", KNOBS(ENERGY), { "walls, steel", "stripes, second color", "metal" }, energy },
    { "factory", "manufacturing", "What stands in a factory: assembly lines, robots, presses, lathes, looms, racks and gears.", KNOBS(FACTORY), { "paint", "what is made, second color", "metal" }, factory },
    { "home", "home", "Houses and flats, what stands in the yard, and the rooms inside.", KNOBS(HOME), { "walls, cloth", "roof, second color", "doors, third color" }, home },
    { "solid", "geometry", "Solids, stars, knots, bands with one side, sponges, fractals and curves. Whole, open or as a frame, one inside the other.", KNOBS(SOLID), { "color", "second color", "third color, edges" }, solid },
    { "cowtown", "Fort Worth", "The landmarks of Fort Worth at their true height, and the garages, storefronts, ranch houses and longhorns between them.", KNOBS(COWTOWN), { "walls", "roof, glass, second color", "trim, third color" }, cowtown },
    { "earth", "Earth", "The Earth from measured maps: 127.42 m across, 1 to 100,000. Everest is 9 cm high on it, the deepest sea 11 cm deep. Raise the mountains to see more of them.", KNOBS(EARTH), { "wood of the stand", "brass of the stand", "not used" }, earth },
    { "token", "style piece", "What the styles put into a land: trees of balls, cones and cubes, coins, stars, pipes, light towers and crates.", KNOBS(TOKEN), { "color", "second color", "third color, light" }, token },
    { "nook", "cave detail", "What makes the walls and the floor of a cave: ledges, buttresses, rubble, flowstone, fungi, roots, torches, boards. Scatter it with \"held by\" on the walls.", KNOBS(NOOK), { "stone, wood", "second color", "light, third color" }, nook },
    { "wonder", "wonder", "What people travel far to see: travertine, basalt, geysers, hoodoos, frozen falls. And what people dug, cut and poured: locks, storm barriers, stepwells, dry docks, temples in the rock, mazes.", KNOBS(WONDER), { "stone, paint", "second color", "third color" }, wonder },
    { "piste", "in the snow", "What stands on a ski slope: lift stations, a lodge, snow cannons, gates, a ski jump, and who comes down it. The lifts themselves are lines: string them over the land with the Road tool or an Exact road.", KNOBS(PISTE), { "paint, coat", "second color", "third color" }, piste },
    { "art", "sculpture", "For a park: bent steel, a mobile, painted boulders, a mirror bean, a balloon dog, a giant spider, letters to climb on.", KNOBS(ART), { "color", "second color", "third color" }, artwork },
    { "spray", "graffiti", "Names in real letters, tags and murals, by themselves to put on any wall, or on walls, trains, houses, an underpass and a skate park. Another seed writes something else.", KNOBS(SPRAY), { "paint", "outline, second color", "wall, third color" }, sprayed },
    { "marvel", "beyond nature", "What nature never made: mountains that open like a flower with water running down their petals, a tree of light, rivers in the air, floating gardens. Rings of petals, tree and river fit into each other on one spot.", KNOBS(MARVEL), { "deep color, bark, rock", "color, blossom, meadow", "pale color, light" }, marvel },
};
#undef KNOBS
static const int NKIND = sizeof KINDS / sizeof KINDS[0];
static_assert(NKIND == K_MARVEL + 1, "these kinds come last, or their numbers have to follow them");

// ---- to start from
struct Preset {
    const char* name;
    int kind;
    float v[MAXK];
    u32 c[3];
};
static const Preset PRESETS[] = {
    // height, width, bare, shape, branches, twigs, thick, hang, crooked, trunks, roots, lean, wind, leaves, many, size, second
    { "oak", 0, { 13, 1.05f, .22f, 0, 260, .45f, 1.5f, -.05f, .32f, 1, .45f, 0, 0, 1, .85f, 1.05f, .5f }, { 0x5d4a38, 0x4f7434, 0x7d9440 } },
    { "maple in autumn", 0, { 14, .8f, .2f, 1, 280, .5f, 1.1f, -.15f, .2f, 1, .25f, 0, 0, 3, 1, 1.5f, 1 }, { 0x564639, 0xc4512a, 0xe0a035 } },
    { "willow", 0, { 11, 1.25f, .3f, 0, 170, .35f, 1.5f, .25f, .35f, 1, .3f, .08f, 0, 4, 1, 1.35f, .5f }, { 0x5c5040, 0x7f9a48, 0xa5b45c } },
    { "acacia", 0, { 9, 1.55f, .38f, 3, 190, .4f, 1.1f, -.1f, .4f, 1, .1f, .1f, 0, 2, .9f, .9f, .4f }, { 0x6b5642, 0x6f7f3c, 0x8f9448 } },
    { "cherry in bloom", 0, { 7.5f, 1.2f, .24f, 0, 260, .55f, 1.25f, -.05f, .35f, 1, .15f, .05f, 0, 3, 1, 1.6f, 1 }, { 0x4c3a36, 0xf0b6c6, 0xfbe6ea } },
    { "poplar", 0, { 20, .2f, .08f, 4, 320, .5f, .8f, -.6f, .1f, 1, .1f, 0, 0, 1, .95f, .55f, .5f }, { 0x6a6152, 0x55793a, 0x7a9446 } },
    { "blown by the wind", 0, { 7, 1.3f, .26f, 1, 200, .4f, 1.5f, 0, .5f, 1, .5f, .15f, .95f, 2, .9f, .85f, .4f }, { 0x5a4d40, 0x4d6a38, 0x6c7f42 } },
    { "bonsai", 0, { 1.1f, 1.25f, .2f, 5, 110, .3f, 2.9f, .05f, .85f, 1, .9f, .35f, 0, 2, 1, 1.25f, .3f }, { 0x5a4334, 0x3f6636, 0x5f8242 } },
    { "bare in winter", 0, { 12, 1, .2f, 0, 420, .75f, 1.1f, -.1f, .3f, 1, .3f, 0, 0, 0, 0, 1, 0 }, { 0x4f463d, 0x4f7434, 0x7d9440 } },
    { "birch clump", 0, { 12, .55f, .3f, 1, 230, .5f, .65f, -.2f, .15f, 4, 0, 0, 0, 3, .8f, 1.3f, .8f }, { 0xd8d4c8, 0x7c9a40, 0xb0b04c } },
    { "baobab", 0, { 15, .95f, .56f, 0, 240, .65f, 3.7f, -.1f, .12f, 1, .5f, 0, 0, 1, .75f, .55f, .5f }, { 0x8a7360, 0x68803c, 0x8d9646 } },
    // height, width, bare, lean, thick, layers, each, hang, curl, bulge, needles, ragged, dead, snow
    { "spruce", 1, { 16, .38f, .08f, 0, 1, 20, 7, .55f, .35f, 1.1f, 1.1f, .25f, .2f, 0 }, { 0x54443a, 0x2f5136, 0xf0f4f8 } },
    { "spruce in snow", 1, { 14, .42f, .06f, 0, 1.1f, 17, 7, .8f, .2f, 1.1f, 1.2f, .2f, .1f, .8f }, { 0x4b3f38, 0x35553f, 0xf0f4f8 } },
    { "old pine", 1, { 19, .5f, .5f, .15f, 1.4f, 10, 6, .1f, .5f, 2.2f, 1.7f, .6f, .9f, 0 }, { 0x8a5a40, 0x47693a, 0xf0f4f8 } },
    { "tall thin fir", 1, { 24, .16f, .05f, 0, .9f, 30, 6, .9f, .3f, 1.2f, 1.3f, .35f, .2f, 0 }, { 0x4e4238, 0x2b4a3c, 0xf0f4f8 } },
    { "golden larch", 1, { 17, .4f, .15f, .05f, 1, 18, 6, .3f, .5f, 1, .9f, .45f, .4f, 0 }, { 0x5e4b3c, 0xc79a34, 0xf0f4f8 } },
    // height, curve, thick, foot, crown, many, length, droop, upright, leaflets, dead, fruit
    { "coconut palm", 2, { 9, .5f, 1, .6f, 0, 17, 3.6f, .95f, .25f, 1, .15f, 6 }, { 0x8c7458, 0x5a8a38, 0x8a6a3c } },
    { "fan palm", 2, { 11, .08f, 1.5f, .3f, 1, 26, 2.3f, .5f, .15f, 1, .9f, 0 }, { 0x7f6a54, 0x5f8544, 0xa68a58 } },
    { "tree fern", 2, { 2.6f, .2f, 1.3f, .2f, 0, 20, 2.3f, 1.1f, .5f, .9f, .5f, 0 }, { 0x4a382c, 0x4e8a34, 0x7d6238 } },
    // height, many, differ, patch, made of, width, splay, bend, wind, flower, kind, size, petals
    { "tall grass", 3, { .9f, 46, .6f, .8f, 0, .035f, .45f, .9f, .1f, 0, 2, .1f, 5 }, { 0x7a9440, 0xc8b060, 0xb09a50 } },
    { "forest fern", 3, { .85f, 13, .35f, .1f, 2, .17f, .85f, 1.1f, 0, 0, 0, .1f, 5 }, { 0x4a7a32, 0xffffff, 0xffffff } },
    { "daisies", 3, { .45f, 30, .5f, 1.0f, 3, .04f, .3f, .3f, .05f, .9f, 0, .2f, 13 }, { 0x5a8038, 0xf6f4ec, 0xe8b830 } },
    { "tulips", 3, { .5f, 18, .3f, .9f, 1, .13f, .3f, .35f, 0, .6f, 1, .2f, 6 }, { 0x5f8f4a, 0xd0342c, 0xe8c040 } },
    { "lavender", 3, { .7f, 40, .35f, .5f, 3, .018f, .55f, .15f, 0, .95f, 2, .1f, 5 }, { 0x7d9068, 0x7a5fc0, 0x9a84d6 } },
    { "wheat field", 3, { 1, 44, .2f, 1.5f, 3, .016f, .12f, .25f, .15f, 1, 2, .07f, 5 }, { 0xc8a850, 0xe0bc58, 0xb8923c } },
    { "agave", 3, { 1.2f, 26, .4f, .12f, 1, .2f, 1.25f, .1f, 0, 0, 0, .1f, 5 }, { 0x7f9c86, 0xe0c060, 0xffffff } },
    { "big leaves", 3, { 2.2f, 9, .4f, .25f, 1, .36f, .5f, 1.1f, 0, .1f, 1, .18f, 5 }, { 0x3f8038, 0xe06030, 0xf0c040 } },
    { "bluebells", 3, { .4f, 20, .3f, .9f, 0, .05f, .5f, .9f, 0, .7f, 3, .11f, 5 }, { 0x4f8040, 0x5a6fd0, 0xa0b0f0 } },
    { "buttercups", 3, { .35f, 34, .5f, 1.1f, 3, .03f, .4f, .4f, .05f, .9f, 1, .09f, 5 }, { 0x5c8a38, 0xf4cc24, 0xe0a818 } },
    { "crocuses", 3, { .14f, 22, .3f, .8f, 0, .06f, .35f, .5f, 0, .75f, 1, .42f, 6 }, { 0x5a8040, 0x8a5cc0, 0xf0a020 } },
    { "barley", 3, { .8f, 40, .2f, 1.3f, 0, .018f, .16f, .7f, .1f, .8f, 2, .10f, 5 }, { 0xb8b05c, 0xe0cc80, 0xd0b468 } },
    { "red fescue", 3, { .5f, 70, .5f, .35f, 0, .022f, .75f, 1.3f, 0, .12f, 2, .10f, 5 }, { 0x7c8c50, 0xb87c68, 0xa06458 } },
    { "blue fescue", 3, { .32f, 85, .35f, .12f, 0, .024f, 1.1f, .55f, 0, 0, 2, .10f, 5 }, { 0x7c9ca4, 0xc8c090, 0xa89c70 } },
    { "bracken", 3, { 1.5f, 11, .45f, .5f, 2, .22f, .55f, 1.5f, 0, 0, 0, .1f, 5 }, { 0x6c8434, 0xffffff, 0xffffff } },
#include "growfloras.inc"
    // width, height, depth, boxy, narrow, lean, lumpy, lumps, chips, deep, layers, worn, moss, stones, sunk
    { "chipped granite", 4, { 2.6f, 1.9f, 2.2f, .35f, .15f, 0, .35f, 1, 18, .55f, 0, 0, 0, 5, .2f }, { 0x8f8a84, 0x6f6a68, 0x6a7c3a } },
    { "mossy boulder", 4, { 3, 2, 2.6f, .1f, .1f, 0, .55f, 1.1f, 6, .4f, 0, 0, .62f, 7, .28f }, { 0x77736c, 0x5e5a56, 0x5f7a34 } },
    { "layered tower", 4, { 5, 17, 4.6f, .55f, .1f, .04f, .4f, 1, 5, .3f, 12, .8f, 0, 6, .05f }, { 0xc0764a, 0xe0ac78, 0x7c8a48 } },
    { "balancing rock", 4, { 4.2f, 6, 3.8f, .4f, -.75f, .06f, .4f, 1.2f, 4, .3f, 8, .55f, 0, 4, .03f }, { 0xb06a48, 0xd09a70, 0x7c8a48 } },
    { "slate slab", 4, { 3.4f, .9f, 2.4f, .8f, .1f, 0, .2f, .8f, 10, .4f, 9, .4f, .2f, 5, .1f }, { 0x5f676e, 0x7b848a, 0x6a7c3a } },
    { "standing stone", 4, { 1.4f, 4.4f, .9f, .6f, .35f, .08f, .3f, 1.1f, 12, .45f, 0, 0, .3f, 3, .15f }, { 0x86837c, 0x6b6862, 0x6f7f40 } },
    // length, many, thick, differ, splay, patch, sides, point, crooked, stone, glows
    { "crystal cluster", 5, { 2.4f, 18, .17f, .75f, .85f, .45f, 6, .2f, .5f, .5f, 0 }, { 0x9a7fd8, 0xe0d0ff, 0x6c6670 } },
    { "glowing shards", 5, { 4.5f, 9, .13f, .6f, .5f, .4f, 4, .45f, .3f, .3f, 1 }, { 0x38c8d8, 0xb8fff4, 0x3c4450 } },
    { "salt spikes", 5, { 1.2f, 46, .1f, .55f, 1.3f, .7f, 5, .6f, .2f, .6f, 0 }, { 0xe8e4dc, 0xffffff, 0xb8aea0 } },
    // height, many, differ, patch, stem, foot, bend, width, cap height, rim, wavy, spots, ring, glows
    { "fly agaric", 6, { .35f, 4, .6f, 1.6f, .14f, .7f, .12f, .85f, .5f, 0, .1f, 18, 1, 0 }, { 0xc0281c, 0xeee6d4, 0xfaf4e6 } },
    { "giant toadstool", 6, { 7, 3, .6f, 1.1f, .16f, .5f, .3f, 1.15f, .55f, -.25f, .3f, 14, 1, 0 }, { 0xb06a3c, 0xe0d2b4, 0xe8c890 } },
    { "glowing caps", 6, { 1.4f, 11, .75f, 1.5f, .08f, .2f, .4f, .6f, .75f, -.35f, .15f, 0, 0, 1 }, { 0x58d8c0, 0x88a8b0, 0xffffff } },
    { "chanterelles", 6, { .22f, 9, .7f, 3.6f, .26f, 0, .3f, .8f, .6f, 1, .5f, 0, 0, 0 }, { 0xe0a030, 0xd8942c, 0xffffff } },
    // height, width, sides, narrow, grooves, drums, head, broken, slipped, lean, worn, fallen, moss
    { "temple column", 7, { 8, 1.2f, 16, .16f, .8f, 6, 1, 0, 0, 0, .05f, 0, 0 }, { 0xd8ccb4, 0xb09c7c, 0x74843c } },
    { "ruined column", 7, { 8, 1.2f, 14, .14f, .7f, 7, 1, .55f, .5f, .06f, .5f, 6, .45f }, { 0xc4b89e, 0x8c7c62, 0x6c7c38 } },
    { "leaning pillar", 7, { 6, 1.3f, 5, .3f, 0, 4, 0, 0, .7f, .4f, .4f, 4, .3f }, { 0x8a8680, 0x605c58, 0x66763a } },
    // width, depth, floors, floor height, narrower, wing, stilts, crooked, roof, steep, overhang, swing, chimneys, every, size, shape, lit, walls, broken, overgrown
    { "cottage", 8, { 8, 6, 1, 2.8f, 0, 0, 0, .12f, 1, 1.05f, .6f, .1f, 1, 2.2f, .35f, 0, .3f, 0, 0, .12f }, { 0xd8ccb4, 0x8a5a3c, 0x5a4434 } },
    { "timbered house", 8, { 9, 7.5f, 3, 2.7f, 0, 0, 0, .1f, 1, 1.35f, .5f, .1f, 1, 1.8f, .4f, 0, .25f, 1, 0, 0 }, { 0xe4d8bc, 0x7a3f30, 0x4a3428 } },
    { "crooked house", 8, { 5.5f, 5, 4, 2.6f, 0, 0, 0, .95f, 1, 1.9f, .6f, .35f, 2, 1.9f, .4f, 0, .5f, 1, 0, 0 }, { 0xb8a88c, 0x4a4a5c, 0x3c2c26 } },
    { "manor", 8, { 20, 10, 2, 3.6f, 0, .6f, 0, 0, 2, .8f, .5f, 0, 4, 2.6f, .5f, 0, .35f, 2, 0, .15f }, { 0xc8b898, 0x5c6470, 0xf0ead8 } },
    { "town house", 8, { 9, 11, 4, 3.2f, 0, 0, 0, 0, 2, .7f, .4f, 0, 2, 2.1f, .5f, 1, .3f, 2, 0, 0 }, { 0xb06a50, 0x4c4a50, 0xe8dcc4 } },
    { "apartment block", 8, { 24, 12, 8, 2.9f, 0, 0, 0, 0, 0, .8f, 0, 0, 0, 3, .6f, 0, .35f, 3, 0, 0 }, { 0xc4c0b4, 0x6a6a6a, 0x70828c } },
    { "stepped skyscraper", 8, { 24, 24, 22, 3.5f, .035f, 0, 0, 0, 0, 1, 0, 0, 0, 3, .85f, 0, .4f, 0, 0, 0 }, { 0x9a8c7c, 0x5c5854, 0xb8a888 } },
    { "pagoda", 8, { 11, 11, 5, 3.2f, .13f, 0, 0, 0, 3, .75f, 1.5f, .85f, 0, 2.2f, .45f, 0, .5f, 1, 0, 0 }, { 0xb84a34, 0x3c5a50, 0x5a2a22 } },
    { "hut on stilts", 8, { 5, 4.4f, 1, 2.4f, 0, 0, 2.4f, .2f, 1, 1.4f, .8f, .3f, 0, 1.8f, .35f, 0, .4f, 0, 0, 0 }, { 0x9a7a52, 0xb89a5c, 0x6a4c34 } },
    { "ruined house", 8, { 11, 8, 2, 3.2f, 0, .4f, 0, 0, 1, 1, .5f, 0, 0, 2.4f, .45f, 0, 0, 0, .6f, .45f }, { 0xa89c86, 0x6a4a3c, 0x5a4a3c } },
    { "bombed-out block", 8, { 20, 11, 6, 3, 0, 0, 0, 0, 0, .8f, 0, 0, 0, 2.6f, .65f, 0, 0, 0, .68f, .2f }, { 0x9c968c, 0x6a6a6a, 0x60605c } },
    // height, width, sides, narrow, foot, lean, twist, on top, sticks out, roof, rows, each, size, shape, lit, stripes, rough, broken, overgrown
    { "castle tower", 9, { 18, 8, 16, .1f, .25f, 0, 0, 1, .4f, 1, 4, 5, .22f, 1, .2f, 0, .75f, 0, .15f }, { 0x9a9488, 0x5c5044, 0x4a3c30 } },
    { "wizard's tower", 9, { 26, 5.5f, 8, .35f, .5f, .05f, .7f, 2, .75f, 1.7f, 6, 3, .4f, 2, .6f, 0, .6f, 0, .25f }, { 0x8a8494, 0x4a3a7a, 0xd8b050 } },
    { "lighthouse", 9, { 24, 7, 20, .42f, .25f, 0, 0, 5, .4f, .9f, 5, 2, .3f, 1, .3f, 1, .1f, 0, 0 }, { 0xf0ece0, 0x3a3c44, 0xc43c30 } },
    { "bell tower", 9, { 24, 5.5f, 4, .08f, .05f, 0, 0, 2, .25f, 1.1f, 4, 4, .75f, 1, 0, 0, .35f, 0, 0 }, { 0xc89a70, 0x8a4834, 0xe8dcc4 } },
    { "onion tower", 9, { 17, 5, 12, .1f, .1f, 0, 0, 4, .1f, 1.7f, 3, 6, .5f, 1, .4f, 2, .1f, 0, 0 }, { 0xf0e8d8, 0x2f7a6a, 0xd06a4a } },
    { "factory chimney", 9, { 34, 4, 16, .4f, .3f, 0, 0, 0, .2f, 1, 0, 1, .1f, 0, 0, 0, .5f, 0, 0 }, { 0xa05a44, 0x5c5044, 0xe8dcc4 } },
    { "broken watchtower", 9, { 16, 7, 14, .12f, .3f, 0, 0, 1, .2f, 1, 4, 4, .28f, 1, 0, 0, .8f, .75f, .5f }, { 0x968e80, 0x5c5044, 0x4a3c30 } },
    // length, height, thick, stories, bends, back, openings, wide, tall, shape, top, pillars, stone, differ, broken, fallen, overgrown
    { "garden wall", 10, { 9, 1.6f, .45f, 1, 0, 0, 0, .5f, .8f, 0, 3, .35f, .4f, .8f, 0, 0, .3f }, { 0x9c9284, 0x7c7468, 0 } },
    { "castle wall", 10, { 26, 8, 2.4f, 1, 0, 0, 0, .5f, .5f, 1, 1, .5f, .8f, .7f, 0, 0, .12f }, { 0x9a9488, 0x7e786e, 0 } },
    { "castle gate", 10, { 12, 9, 3, 1, 0, 0, 1, .36f, .6f, 2, 1, .9f, .8f, .7f, 0, 0, .1f }, { 0x9a9488, 0x7e786e, 0 } },
    { "aqueduct", 10, { 60, 20, 2.6f, 2, 0, 0, 8, .74f, .86f, 1, 2, .35f, .9f, .6f, 0, 0, 0 }, { 0xc8b08a, 0xa88c68, 0 } },
    { "stone bridge", 10, { 24, 3.2f, 4, 1, 0, 2.6f, 3, .74f, .8f, 1, 2, .4f, .6f, .7f, 0, 0, .2f }, { 0x9c948a, 0x7c746a, 0 } },
    { "arena", 10, { 126, 17, 3, 3, 1, 0, 22, .58f, .74f, 1, 3, .3f, 1.2f, .5f, 0, 0, 0 }, { 0xd0b890, 0xb09468, 0 } },
    { "ruined arena", 10, { 120, 16, 3, 3, 1, 0, 28, .58f, .74f, 1, 3, .2f, 1.2f, .7f, .6f, 40, .35f }, { 0xc8b08a, 0xa08660, 0 } },
    { "abbey in ruins", 10, { 28, 13, 1.2f, 1, 0, 0, 5, .52f, .72f, 2, 0, .6f, .6f, .7f, .3f, 24, .5f }, { 0xa8a294, 0x868072, 0 } },
    { "crumbling wall", 10, { 14, 3, .8f, 1, .08f, 0, 0, .5f, .8f, 0, 0, 0, .5f, .9f, .75f, 22, .5f }, { 0x968e80, 0x766e62, 0 } },
    // width, made of, stone, higher, domed, ruts, grass, ragged, worn, edge, painted, beside, every, climb, banks, level, bridge, from, length, bends
    { "deer trail", 11, { .8f, 0, .3f, .02f, 0, 0, .1f, .8f, .5f, 0, 0, 0, 12, 45, 1.5f, .3f, 0, 2, 12, .6f }, { 0x8a7050, 0x6c5438, 0x86807a } },
    { "forest track", 11, { 2.8f, 0, .3f, .05f, .2f, .8f, .55f, .6f, .4f, 0, 0, 0, 12, 24, 4, .75f, 0, 3, 14, .4f }, { 0x8c7452, 0x5e4a34, 0x86807a } },
    { "garden path", 11, { 1.6f, 1, .3f, .04f, .2f, 0, 0, .1f, .2f, 2, 0, 0, 12, 25, 2, .85f, 0, 2, 12, .7f }, { 0xc8b896, 0xa08c6c, 0x9a948a } },
    { "stepping stones", 11, { .9f, 6, .55f, .03f, 0, 0, 0, .5f, .1f, 0, 0, 0, 12, 45, 1.5f, .3f, 0, 2, 10, .6f }, { 0x98948a, 0x7a766c, 0x86807a } },
    { "gravel drive", 11, { 3.6f, 1, .3f, .06f, .4f, .4f, .2f, .25f, .3f, 4, 0, 0, 12, 15, 5, .95f, 0, 3, 16, .3f }, { 0xb0a48c, 0x847860, 0x74573c } },
    { "cobbled street", 11, { 5, 2, .3f, .08f, .5f, 0, 0, 0, .15f, 1, 0, 1, 18, 14, 5, 1, 1, 3, 14, .25f }, { 0x8c8880, 0x6c665e, 0xa09a8e } },
    { "brick lane", 11, { 3, 3, .22f, .07f, .3f, 0, 0, 0, .25f, 2, 0, 0, 12, 16, 4, 1, 1, 3, 12, .4f }, { 0xa45c44, 0x7e4434, 0x9a9184 } },
    { "roman road", 11, { 4.4f, 3, .8f, .22f, .6f, .35f, 0, .1f, .5f, 2, 0, 3, 14, 12, 5, 1, 1, 3, 16, 0 }, { 0xa49c8c, 0x827a6a, 0xb4ac9a } },
    { "country road", 11, { 5.6f, 4, .3f, .06f, .4f, 0, 0, .12f, .5f, 0, 2, 2, 24, 11, 7, 1, 1, 4, 20, .4f }, { 0x55565a, 0x46474a, 0xd8d2c2 } },
    { "city street", 11, { 8, 4, .3f, .06f, .4f, 0, 0, 0, .2f, 5, 2, 1, 24, 9, 6, 1, 2, 5, 20, .1f }, { 0x3e4046, 0x35373c, 0xb0aca2 } },
    { "highway", 11, { 21, 4, .3f, .2f, .3f, 0, 0, 0, .15f, 6, 3, 0, 40, 5, 14, 1, 2, 6, 40, .1f }, { 0x46484e, 0x3a3c40, 0xb8bcc0 } },
    { "mountain road", 11, { 5, 4, .3f, .06f, .2f, 0, 0, .15f, .55f, 3, 1, 0, 40, 9, 6, 1, 1, 4, 20, .7f }, { 0x5a5856, 0x4a4846, 0x9a9184 } },
    { "village street", 11, { 4, 0, .3f, .05f, .3f, .5f, .1f, .45f, .3f, 0, 0, 4, 17, 14, 5, .9f, 0, 3, 14, .3f }, { 0x9c8460, 0x6e583c, 0x86807a } },
    { "boardwalk", 11, { 2, 5, .24f, .4f, 0, 0, 0, .3f, .25f, 0, 0, 0, 12, 20, 2, .8f, 0, 2, 12, .3f }, { 0x9a7c58, 0x7c6244, 0x74573c } },
    { "railway", 11, { 3.4f, 7, .3f, .35f, .3f, 0, 0, .1f, .1f, 0, 0, 0, 40, 4, 8, 1, 1, 5, 20, .15f }, { 0x8a837a, 0x5a4636, 0x7c6a60 } },
    { "forgotten railway", 11, { 3.2f, 7, .3f, .15f, .2f, 0, 0, .6f, .8f, 0, 0, 0, 40, 6, 6, .8f, 1, 4, 18, .3f }, { 0x7c7a62, 0x5c4c3a, 0x8a5236 } },
    { "old highway", 11, { 6.4f, 4, .3f, .06f, .4f, 0, 0, .15f, .75f, 0, 2, 5, 32, 10, 8, 1, 2, 4, 40, .15f }, { 0x5c5a58, 0x4a4846, 0xc8c0ae } },
    // height, width, built as, narrow, sections, lean, wires, reach, platforms, foot, tip, rings, each, dishes, dish, rods, big dish, stripes, lights, pine
    { "radio mast", 12, { 90, 1.3f, 0, 0, 40, 0, 4, .55f, 0, 2, 7, 0, 3, 0, 1, 0, 0, 7, 4, 0 }, { 0xd8d4cc, 0xc03a2a, 0xe8e6e0 } },
    { "broadcast tower", 12, { 74, 14, 1, .9f, 16, 0, 0, .5f, 2, 3, 14, 0, 3, 3, 2.4f, 0, 0, 7, 3, 0 }, { 0xdcd8d0, 0xc03a2a, 0xe8e6e0 } },
    { "cell tower", 12, { 30, 1.3f, 2, .55f, 6, 0, 0, .5f, 0, 3, 1.6f, 2, 9, 1, .9f, 0, 0, 0, 1, 0 }, { 0xa8adb0, 0xc03a2a, 0xe6e8e6 } },
    { "lattice cell tower", 12, { 42, 4.4f, 0, .72f, 14, 0, 0, .5f, 0, 3, 2, 3, 6, 3, 1.5f, 2, 0, 0, 1, 0 }, { 0xa4a9ac, 0xc03a2a, 0xe6e8e6 } },
    { "cell tower in disguise", 12, { 24, 1, 2, .5f, 6, 0, 0, .5f, 0, 1, 0, 1, 9, 0, 1, 0, 0, 0, 0, 1 }, { 0x5c4636, 0xc03a2a, 0x4c5e40 } },
    { "relay tower", 12, { 48, 7, 1, .62f, 12, 0, 0, .5f, 3, 3, 4, 0, 3, 9, 3.2f, 0, 0, 0, 2, 0 }, { 0xb0b0a8, 0xc03a2a, 0xeceae2 } },
    { "ham radio mast", 12, { 16, .45f, 0, 0, 14, 0, 2, .45f, 0, 1, 1.5f, 0, 3, 0, 1, 7, 0, 0, 0, 0 }, { 0xb4b6b4, 0xc03a2a, 0xe8e6e0 } },
    { "rooftop antenna", 12, { 3.4f, .1f, 2, 0, 3, 0, 0, .4f, 0, 0, 0, 0, 3, 1, .8f, 5, 0, 0, 0, 0 }, { 0xa8a8a4, 0xc03a2a, 0xd8d6d0 } },
    { "satellite dish", 12, { 3, 1.1f, 2, .2f, 3, 0, 0, .5f, 0, 1, 0, 0, 3, 0, 1, 0, 6, 0, 0, 0 }, { 0x9ca0a2, 0xc03a2a, 0xf0efea } },
    { "radio telescope", 12, { 13, 11, 1, .4f, 5, 0, 0, .5f, 1, 2, 0, 0, 3, 0, 1, 0, 28, 0, 0, 0 }, { 0xc4c6c4, 0xc03a2a, 0xf4f3ee } },
    { "forgotten radio mast", 12, { 38, 1.1f, 0, .1f, 18, .5f, 1, .5f, 0, 2, 3, 0, 3, 1, 2, 2, 0, 6, 0, 0 }, { 0x8a6a52, 0x9a4a36, 0xa89a86 } },
    // height, thick, on, arms, arm, wires, insulators, top wire, cables, sag, thick, balls, every, cans, crooked, torn, birds, clears, poles, bends
    { "telephone poles", 13, { 8.5f, .3f, 0, 1, 1.1f, 4, .12f, 0, 1, .018f, 2.4f, 0, 34, 0, .25f, 0, .4f, 2, 3, .1f }, { 0x6e5844, 0x7fa39a, 0x26282a } },
    { "power poles", 13, { 11, .36f, 0, 1, 1.3f, 3, .2f, 0, 3, .02f, 2.6f, 0, 38, .5f, .12f, 0, .25f, 3, 3, 0 }, { 0x77624c, 0xa8a49a, 0x26282a } },
    { "concrete poles", 13, { 13, .5f, 1, 2, 1.1f, 2, .3f, 0, 1, .02f, 2.6f, 0, 44, 0, 0, 0, .1f, 3, 3, 0 }, { 0xb4b0a6, 0x7c5a48, 0x2a2c2e } },
    { "two-pole line", 13, { 19, .5f, 3, 1, 5, 3, 1.4f, 0, 0, .028f, 3.2f, 0, 80, 0, .05f, 0, 0, 7, 3, 0 }, { 0x6a523e, 0x8a9a9c, 0x34383a } },
    { "high voltage pylons", 13, { 44, 8, 4, 3, 8, 2, 2.6f, 1, 0, .035f, 4.4f, 0, 110, 0, 0, 0, 0, 9, 2, 0 }, { 0x9aa0a2, 0x6c8478, 0x3a3e40 } },
    { "pylons over a river", 13, { 66, 13, 4, 2, 11, 4, 3.4f, 1, 0, .05f, 5, .7f, 200, 0, 0, 0, 0, 14, 2, 0 }, { 0xb8b4aa, 0x6c8478, 0x3a3e40 } },
    { "slim steel pylons", 13, { 30, 1.5f, 2, 3, 3.6f, 2, 1.8f, 1, 0, .03f, 3.8f, 0, 85, 0, 0, 0, 0, 7, 2, 0 }, { 0xb4babc, 0x84766c, 0x3a3e40 } },
    { "forgotten line", 13, { 8, .3f, 0, 2, .9f, 4, .12f, 0, 1, .035f, 2.4f, 0, 32, 0, 1, .9f, .5f, 0, 4, .15f }, { 0x857a6c, 0x86a89c, 0x2c2a28 } },
    { "road with traffic", 11, { 7, 4, .3f, .06f, .4f, 0, 0, .05f, .3f, 0, 2, 0, 24, 11, 7, 1, 1, 4, 34, .15f, .6f }, { 0x505156, 0x444549, 0xd8d2c2 } },
    { "railway with a train", 11, { 3.4f, 7, .3f, .35f, .3f, 0, 0, .1f, .1f, 0, 0, 0, 40, 4, 8, 1, 1, 5, 44, 0, .5f }, { 0x8a837a, 0x5a4636, 0x7c6a60 } },
    { "haul road", 11, { 8.5f, 1, .3f, .1f, .3f, .6f, 0, .3f, .5f, 0, 0, 0, 24, 11, 8, 1, 2, 4, 30, .3f, 0 }, { 0xa8967c, 0x7c6a52, 0x74573c } },
    // length, width, height, off the ground, nose, cab, slant, round, load, up to, on, axles, wheel, back, trailers, long, they carry, extras, painted, any, rust, wreck, lights
    { "small car", 14, { 3.6f, 1.62f, 1.5f, .18f, .23f, .64f, .55f, .75f, 1, .8f, 0, 2, .58f, 1, 0, 4, 0, 0, 0, .85f, .03f, 0, 0 }, { 0xb23a30, 0x2c2c30, 0xa8acb0 } },
    { "sedan", 14, { 4.6f, 1.8f, 1.44f, .17f, .26f, .54f, .8f, .7f, 1, .8f, 0, 2, .64f, 1, 0, 4, 0, 0, 0, .9f, .03f, 0, 0 }, { 0x2f5c8c, 0x2c2c30, 0xb0b4b8 } },
    { "station wagon", 14, { 4.7f, 1.8f, 1.5f, .18f, .25f, .72f, .5f, .45f, 1, .8f, 0, 2, .64f, 1, 0, 4, 0, 1, 1, .8f, .08f, 0, 0 }, { 0x4c6b48, 0xa08460, 0xa8acb0 } },
    { "taxi", 14, { 4.6f, 1.8f, 1.48f, .17f, .26f, .54f, .7f, .6f, 1, .8f, 0, 2, .64f, 1, 0, 4, 0, 6, 3, 0, .03f, 0, 1 }, { 0xe0a81c, 0x1c1c1e, 0xa8acb0 } },
    { "police car", 14, { 4.8f, 1.85f, 1.46f, .17f, .27f, .53f, .75f, .6f, 1, .8f, 0, 2, .66f, 1, 0, 4, 0, 2, 2, 0, .02f, 0, 1 }, { 0x1e222a, 0xe8e8e4, 0xa8acb0 } },
    { "pickup", 14, { 5.2f, 1.9f, 1.82f, .28f, .25f, .33f, .5f, .35f, 2, 1, 0, 2, .76f, 1, 0, 4, 0, 0, 0, .8f, .1f, 0, 0 }, { 0x8c3a30, 0x3c3c40, 0xb4b8bc } },
    { "off-roader", 14, { 4.2f, 1.85f, 1.95f, .36f, .27f, .70f, .15f, .12f, 1, 1, 0, 2, .82f, 1, 0, 4, 0, 4, 0, .5f, .18f, 0, 0 }, { 0x5c6444, 0x3a3c34, 0x8c9094 } },
    { "van", 14, { 5.4f, 2, 2.35f, .24f, .13f, .24f, .85f, .5f, 3, 2.35f, 0, 2, .68f, 1, 0, 4, 0, 0, 0, 0, .06f, 0, 0 }, { 0xe2e2dc, 0xe2e2dc, 0x6c7074 } },
    { "camper van", 14, { 4.6f, 1.85f, 2.05f, .24f, .03f, .96f, .3f, .6f, 1, 1, 0, 2, .66f, 1, 0, 4, 0, 1, 2, 0, .05f, 0, 0 }, { 0x4a8c94, 0xece6d6, 0xc0c4c8 } },
    { "delivery truck", 14, { 7, 2.3f, 2.5f, .34f, .02f, .24f, .25f, .3f, 4, 3.3f, 1, 2, .84f, 1, 0, 6, 4, 0, 0, .5f, .06f, 0, 0 }, { 0x35608c, 0xe0ded6, 0x84888c } },
    { "semi truck", 14, { 6.4f, 2.45f, 3.1f, .42f, .24f, .30f, .15f, .3f, 0, 3.95f, 1, 3, 1, 1, 1, 12.5f, 4, 3, 0, .7f, .04f, 0, 0 }, { 0x9c2c28, 0xdcdad2, 0xc4c8cc } },
    { "tank truck", 14, { 6.2f, 2.45f, 2.95f, .42f, 0, .36f, .15f, .3f, 0, 3.5f, 1, 3, 1, 1, 1, 10.5f, 6, 0, 0, .4f, .05f, 0, 0 }, { 0xe0ded8, 0xc8ccd0, 0x8c9094 } },
    { "logging truck", 14, { 10.5f, 2.45f, 2.9f, .45f, .16f, .19f, .15f, .25f, 8, 3.3f, 1, 3, 1.04f, 1, 0, 8, 8, 3, 0, .3f, .22f, 0, 0 }, { 0x2f6a4c, 0x5c4630, 0x84888c } },
    { "dump truck", 14, { 7.6f, 2.6f, 3, .5f, .15f, .22f, .1f, .15f, 9, 2.9f, 1, 3, 1.1f, 1, 0, 6, 9, 0, 0, 0, .2f, 0, 0 }, { 0xd89a1c, 0xc88c1a, 0x505458 } },
    { "city bus", 14, { 11.5f, 2.5f, 3, .32f, 0, 1, .06f, .3f, 0, 3, 1, 2, .96f, 1, 0, 6, 5, 0, 1, 0, .04f, 0, 1 }, { 0x2c6c8c, 0xe8e6de, 0x5c6064 } },
    { "school bus", 14, { 9.8f, 2.4f, 2.95f, .45f, .13f, .87f, .1f, .25f, 0, 3, 1, 2, .96f, 1, 0, 6, 5, 2, 1, 0, .05f, 0, 0 }, { 0xe2a01a, 0x1c1c1e, 0x3c3e42 } },
    { "fire truck", 14, { 8.8f, 2.5f, 2.8f, .4f, 0, .34f, .1f, .15f, 3, 2.9f, 1, 2, 1.04f, 1, 0, 6, 4, 7, 1, 0, .02f, 0, 1 }, { 0xb01e1a, 0xc8241e, 0xd0d4d8 } },
    { "farm tractor", 14, { 3.9f, 2.1f, 2.65f, .5f, .46f, .38f, .12f, .15f, 0, 1, 0, 2, .92f, 1.78f, 0, 4, 9, 3, 0, .3f, .2f, 0, 0 }, { 0x2f6e34, 0xd8b020, 0x54585c } },
    { "tractor with trailers",14, { 3.9f, 2.1f, 2.65f, .5f, .46f, .38f, .12f, .15f, 1, 2.2f, 0, 2, .92f, 1.78f, 2, 4.4f, 10, 3, 0, 0, .25f, 0, 0 }, { 0xa83224, 0x8c6c40, 0x54585c } },
    { "farm cart", 14, { 2.9f, 1.7f, 1, .38f, 0, 0, 0, 0, 10, 1.5f, 2, 1, 1.15f, 1, 0, 3, 10, 0, 0, 0, .1f, 0, 0 }, { 0x7c5a38, 0x86623e, 0x5c4028 } },
    { "water wagon", 14, { 3.6f, 1.7f, 1.2f, .5f, 0, 0, 0, 0, 6, 2.3f, 2, 2, 1, 1.2f, 0, 3, 6, 0, 0, 0, .1f, 0, 0 }, { 0x7c5a38, 0x946a3e, 0x5c4028 } },
    { "army tank", 14, { 6.8f, 3.4f, 2.5f, .45f, .2f, 0, 0, .1f, 11, 1, 3, 1, .95f, 1, 0, 4, 0, 0, 1, 0, .22f, 0, 0 }, { 0x5a6040, 0xc8c4b0, 0x40443c } },
    { "snowcat", 14, { 4.6f, 2.6f, 2.6f, .45f, .18f, .72f, .15f, .3f, 0, 1, 3, 1, .8f, 1, 0, 4, 0, 4, 1, 0, .06f, 0, 1 }, { 0xc84a1c, 0xe8e6de, 0x4c5054 } },
    { "steam engine", 14, { 9.4f, 2.8f, 4, .9f, .62f, .19f, 0, 0, 9, 2.7f, 4, 3, 1.5f, 1, 0, 9, 9, 5, 0, 0, .12f, 0, 1 }, { 0x24382c, 0x7c2820, 0xa88c48 } },
    { "diesel engine", 14, { 14, 2.9f, 3.9f, 1.05f, .16f, .20f, .1f, .2f, 3, 3.7f, 4, 4, .96f, 1, 0, 11, 4, 3, 1, 0, .1f, 0, 1 }, { 0xb4482a, 0xc8a83c, 0x54585c } },
    { "goods wagon", 14, { 10.5f, 2.8f, 2, 1, 0, 0, 0, 0, 4, 3.8f, 4, 4, .9f, 1, 0, 10, 4, 0, 0, 0, .35f, 0, 0 }, { 0x6c3c2c, 0x7c4230, 0x54504c } },
    { "tank wagon", 14, { 10.5f, 2.8f, 2, 1, 0, 0, 0, 0, 6, 3.7f, 4, 4, .9f, 1, 0, 10, 6, 0, 0, 0, .3f, 0, 0 }, { 0x3c3e42, 0x4c5054, 0x7c8084 } },
    { "coal wagon", 14, { 9, 2.8f, 2, 1, 0, 0, 0, 0, 9, 2.8f, 4, 4, .9f, 1, 0, 9, 9, 0, 0, 0, .45f, 0, 0 }, { 0x4c4844, 0x5c5048, 0x54504c } },
    { "log wagon", 14, { 10.5f, 2.8f, 2, 1, 0, 0, 0, 0, 8, 3.2f, 4, 4, .9f, 1, 0, 10, 8, 0, 0, 0, .3f, 0, 0 }, { 0x4c4844, 0x5c5048, 0x6c6864 } },
    { "passenger coach", 14, { 14.5f, 2.9f, 3.9f, 1, 0, 0, 0, 0, 5, 3.9f, 4, 4, .9f, 1, 0, 14, 5, 0, 0, 0, .06f, 0, 1 }, { 0x2c4c3c, 0x2f5c46, 0xd8cca8 } },
    { "freight train", 14, { 13, 2.9f, 3.9f, 1.05f, .16f, .20f, .1f, .2f, 3, 3.7f, 4, 4, .96f, 1, 3, 10, 4, 3, 1, 0, .19f, 0, 1 }, { 0x2f5078, 0x9c5a34, 0x54585c } },
    { "tram", 14, { 13, 2.4f, 3.4f, .5f, 0, 1, .12f, .35f, 0, 3, 4, 4, .7f, 1, 1, 9, 5, 0, 2, 0, .04f, 0, 1 }, { 0xb8322a, 0xe8dcc0, 0x6c6860 } },
    { "wrecked car", 14, { 4.5f, 1.8f, 1.45f, .17f, .26f, .54f, .7f, .6f, 1, .8f, 0, 2, .62f, 1, 0, 4, 0, 0, 0, .6f, .85f, .9f, 0 }, { 0x7c8a8c, 0x2c2c30, 0x7c6a5c } },
    { "forgotten pickup", 14, { 5, 1.9f, 1.85f, .3f, .26f, .33f, .25f, .75f, 2, 1, 0, 2, .74f, 1, 0, 4, 0, 0, 0, 0, .75f, .5f, 0 }, { 0x6c9a94, 0x3c3c40, 0x8c7a6c } },
    // on, length, width, height, house, long, high, turned, arm, reach, raised, bent, blades, tool, size, weight, pipes, railings, stripes, rust, wreck, lights
    { "excavator", 15, { 0, 4.4f, 3, 1.05f, 2, 4.2f, 2, -35, 1, 9.4f, 48, 105, 3, 1, 1.25f, .7f, 1, 1, 1, .12f, 0, 1 }, { 0xe0a01c, 0x34363a, 0x7c8084 } },
    { "mini digger", 15, { 0, 1.9f, 1.4f, .5f, 4, 1.8f, 1.9f, -30, 1, 4, 50, 110, 3, 1, .55f, .5f, 0, 0, 1, .1f, 0, 0 }, { 0xd8641c, 0x303236, 0x7c8084 } },
    { "bulldozer", 15, { 0, 4.4f, 3, 1.1f, 4, 4.2f, 2.3f, 0, 4, 3.4f, 0, 0, 3, 3, 3.9f, .3f, 1, 0, 0, .25f, 0, 0 }, { 0xd8981c, 0x3c3c3c, 0x8c8c88 } },
    { "wheel loader", 15, { 1, 6, 2.7f, 1.15f, 4, 5.8f, 2.4f, 0, 4, 4, 0, 0, 3, 1, 1.25f, 0, 1, 0, 0, .15f, 0, 1 }, { 0xe0a81c, 0x303236, 0x84888c } },
    { "combine harvester", 15, { 1, 7, 3, 1.4f, 2, 6.6f, 2.5f, 0, 4, 3.8f, 0, 0, 3, 7, 6.4f, 0, 3, 1, 0, .1f, 0, 0 }, { 0x3c7c38, 0xd8b428, 0x8c9094 } },
    { "forklift", 15, { 1, 2.4f, 1.25f, .55f, 4, 2.2f, 1.75f, 0, 5, 3, 85, 20, 3, 6, 1.1f, .8f, 0, 0, 1, .08f, 0, 0 }, { 0xd89a1c, 0x303236, 0x84888c } },
    { "demolition hammer", 15, { 0, 4.6f, 3.1f, 1.1f, 2, 4.4f, 2.1f, -20, 1, 10, 55, 95, 3, 5, 1.9f, .8f, 1, 1, 1, .4f, 0, 0 }, { 0xb8481c, 0x34363a, 0x5c6064 } },
    { "scrap claw", 15, { 0, 4.8f, 3.2f, 1.15f, 2, 4.4f, 2.4f, 40, 1, 12, 58, 100, 3, 4, 2, .9f, 2, 1, 0, .5f, 0, 0 }, { 0x4c7c54, 0x3c3c3c, 0x6c5c50 } },
    { "crawler crane", 15, { 0, 6.4f, 4.8f, 1.3f, 2, 6, 2.4f, 30, 2, 32, 68, 0, 3, 2, 1.5f, .9f, 1, 1, 1, .1f, 0, 0 }, { 0xb8322a, 0x34363a, 0x8c9094 } },
    { "magnet crane", 15, { 3, 9, 7, 9, 2, 6, 2.4f, -50, 2, 20, 45, 0, 3, 9, 2.4f, .8f, 1, 1, 0, .45f, 0, 0 }, { 0x3c6480, 0x44484c, 0x7c7468 } },
    { "tower crane", 15, { 4, 2, 2, 38, 0, 2, 2, -50, 2, 42, 0, 0, 3, 2, 1.7f, .6f, 0, 1, 0, .06f, 0, 1 }, { 0xe0a420, 0x5c6064, 0x9ca0a4 } },
    { "harbor crane", 15, { 3, 13, 11, 14, 2, 8, 3.2f, 60, 2, 34, 52, 0, 3, 2, 2, .9f, 2, 1, 0, .25f, 0, 1 }, { 0x2f5c7c, 0xc8c4b8, 0x84888c } },
    { "pumpjack", 15, { 2, 6.5f, 2.4f, .4f, 0, 1, 1, 0, 3, 8, 12, 0, 3, 0, 1, .8f, 0, 0, 0, .3f, 0, 0 }, { 0x3c4c5c, 0xb8482c, 0x7c8084 } },
    { "drilling rig", 15, { 2, 8, 6, 2.6f, 1, 5, 2.4f, 0, 5, 26, 85, 0, 3, 8, 15, 0, 4, 1, 1, .3f, 0, 1 }, { 0xb8b4a8, 0xb03a28, 0x6c7074 } },
    { "wind turbine", 15, { 5, 3.6f, 3.6f, 62, 5, 8, 3, 20, 6, 32, 0, 0, 3, 0, 1, 0, 0, 0, 0, 0, 0, 0 }, { 0xe8e8e4, 0xe0dcd4, 0xb8bcc0 } },
    { "farm windmill", 15, { 4, 2.6f, 2.6f, 10, 0, 1, 1, -30, 6, 1.7f, 0, 0, 16, 0, 1, 0, 0, 1, 0, .4f, 0, 0 }, { 0xa8a8a0, 0xb0402c, 0x8c8c88 } },
    { "conveyor", 15, { 2, 2, 2.6f, .18f, 0, 1, 1, 0, 7, 18, 22, 0, 3, 0, 1, 0, 0, 0, 0, .3f, 0, 0 }, { 0xc89020, 0x8c7c64, 0x5c6064 } },
    { "generator", 15, { 2, 4.6f, 1.9f, .4f, 1, 4.4f, 1.9f, 0, 0, 1, 0, 0, 3, 0, 1, 0, 5, 0, 1, .15f, 0, 0 }, { 0x4c6c50, 0x34363a, 0x8c9094 } },
    { "factory robot", 15, { 2, 1.3f, 1.3f, .6f, 0, .8f, .8f, 20, 1, 4.2f, 72, 112, 3, 4, .55f, 0, 0, 0, 1, 0, 0, 0 }, { 0xd8601c, 0x34363a, 0x5c6064 } },
    { "boiler house", 15, { 2, 8, 5, .6f, 1, 7.6f, 3.6f, 0, 0, 1, 0, 0, 3, 0, 1, 0, 8, 1, 0, .55f, 0, 0 }, { 0x7c4c38, 0x4c4c4c, 0x8c7c6c } },
    { "forgotten digger", 15, { 0, 4.4f, 3, 1.05f, 2, 4.2f, 2, -35, 1, 9, 25, 75, 3, 1, 1.25f, .6f, 1, 0, 0, .9f, .7f, 0 }, { 0xa8843c, 0x4c4038, 0x6c5c50 } },
    // length, width, height, pointed, tail up, cockpit, rows, span, depth, taper, swept, sit, tips up, tail, fin, engines, many, engine, rotors, propeller, on, painted, left out
    { "airliner", 16, { 38, 3.9f, 4.1f, .45f, .5f, 1, 1, 36, 6.6f, .72f, 26, 0, 5, 0, 6, 1, 2, 2.1f, 0, 1, 1, 3, 0 }, { 0xeceae4, 0x2a5c94, 0xb8bcc0 } },
    { "jumbo jet", 16, { 70, 6.4f, 7.8f, .4f, .5f, 1, 2, 64, 13, .7f, 36, 0, 6, 0, 10, 1, 4, 2.9f, 0, 1, 1, 1, 0 }, { 0xf0eee8, 0xb0322a, 0xb4b8bc } },
    { "propeller airliner", 16, { 27, 2.8f, 2.9f, .5f, .6f, 1, 1, 27, 2.6f, .45f, 3, 2, 2, 1, 4.2f, 5, 2, 1, 0, 3.9f, 1, 1, 0 }, { 0xf0ece0, 0x2c7c70, 0xc4c8ca } },
    { "business jet", 16, { 15, 1.8f, 1.9f, .6f, .4f, 1, 1, 15, 2.6f, .65f, 24, 0, 4, 1, 2.6f, 2, 2, 1, 0, 1, 1, 1, 0 }, { 0xf2f0ea, 0x8c6c3c, 0xc0c4c8 } },
    { "small plane", 16, { 8.2f, 1.15f, 1.2f, .3f, .5f, 5, 0, 11, 1.5f, .25f, 0, 2, 2, 0, 1.4f, 4, 1, .5f, 0, 1.9f, 1, 1, 0 }, { 0xf0ece2, 0xb8382c, 0xece8dc } },
    { "seaplane", 16, { 8.8f, 1.2f, 1.25f, .3f, .5f, 5, 0, 12.5f, 1.6f, .2f, 0, 2, 1.5f, 0, 1.5f, 4, 1, .5f, 0, 2.4f, 3, 1, 0 }, { 0xe0a628, 0x26364c, 0xe8e4d8 } },
    { "glider", 16, { 6.8f, .62f, .78f, .6f, .2f, 2, 0, 15, .9f, .6f, 0, 1, 3, 1, 1.2f, 0, 1, .1f, 0, 1, 0, 3, 0 }, { 0xf4f2ec, 0xc03c30, 0xf0eee8 } },
    { "biplane", 16, { 7.2f, .95f, 1.15f, .25f, .5f, 3, 0, 9, 1.4f, .1f, 5, 3, 2, 0, 1.2f, 4, 1, .5f, 0, 2.3f, 2, 3, 0 }, { 0x2c4c74, 0xe0b030, 0xe0b030 } },
    { "triplane", 16, { 5.8f, .9f, 1.05f, .2f, .5f, 3, 0, 7.2f, 1, .05f, 0, 4, 0, 0, 1, 4, 1, .5f, 0, 2.3f, 2, 3, 0 }, { 0xa82c24, 0xe8e4d8, 0xb03028 } },
    { "crop duster", 16, { 8.4f, 1.1f, 1.4f, .35f, .4f, 2, 0, 13.5f, 2, .1f, 0, 0, 4, 0, 1.5f, 4, 1, .5f, 0, 2.6f, 2, 1, 0 }, { 0xe8b820, 0x2c5c3c, 0xe8b820 } },
    { "old bomber", 16, { 22, 2.3f, 2.5f, .35f, .3f, 4, 0, 31, 4.2f, .6f, 6, 0, 5, 0, 4.2f, 5, 4, 1.2f, 0, 3.4f, 2, 4, 0 }, { 0x6a6e4c, 0x54563c, 0x66694a } },
    { "cargo plane", 16, { 30, 4.2f, 4.3f, .3f, .9f, 1, 0, 40, 4.8f, .55f, 3, 2, 0, 0, 8, 5, 4, 1.3f, 0, 4.1f, 1, 0, 0 }, { 0x8a9296, 0x5c6468, 0x868e92 } },
    { "fighter jet", 16, { 15.5f, 1.7f, 1.7f, .95f, .1f, 2, 0, 10, 5, .8f, 42, 1, -2, 2, 2.4f, 3, 2, 1, 0, 1, 1, 4, 0 }, { 0x8c969c, 0x6c767e, 0x848e94 } },
    { "flying wing", 16, { 15, 4.4f, 2.4f, .75f, .1f, 1, 0, 46, 11, .75f, 33, 1, 0, 4, 1, 0, 1, 1, 0, 1, 1, 0, 0 }, { 0x34373c, 0x34373c, 0x303338 } },
    { "survey drone", 16, { 8, .95f, 1, .2f, .1f, 0, 0, 15, 1.2f, .5f, 2, 1, 2, 3, 1.6f, 6, 1, .4f, 0, 1.7f, 1, 0, 0 }, { 0xb0b6ba, 0x5c6468, 0xacb2b6 } },
    { "helicopter", 16, { 9.5f, 1.5f, 1.55f, .2f, .4f, 4, 0, 0, 1, 0, 0, 0, 0, 5, 1.1f, 0, 1, .5f, 1, 8.5f, 4, 1, 0 }, { 0x26466c, 0xe8e4d8, 0x8c9094 } },
    { "rescue helicopter", 16, { 13, 2.2f, 2.2f, .3f, .5f, 1, 1, 0, 1, 0, 0, 0, 0, 5, 1.6f, 0, 1, .5f, 1, 12.5f, 1, 2, 0 }, { 0xc8341e, 0xf0ece4, 0x9ca0a4 } },
    { "transport helicopter", 16, { 16, 2.5f, 2.6f, .35f, .2f, 1, 1, 0, 1, 0, 0, 0, 0, 4, 1, 0, 1, .5f, 2, 15, 1, 4, 0 }, { 0x565c40, 0x44482f, 0x5c604c } },
    { "camera drone", 16, { .24f, .11f, .06f, .2f, 0, 0, 0, 0, .05f, 0, 0, 0, 0, 4, .05f, 0, 1, .05f, 3, .22f, 4, 0, 0 }, { 0xb8bcc0, 0x5c6064, 0x8c9094 } },
    { "delivery drone", 16, { .72f, .42f, .19f, .2f, 0, 0, 0, 0, .05f, 0, 0, 0, 0, 4, .05f, 0, 1, .05f, 4, .52f, 4, 2, 0 }, { 0xe4e2dc, 0xe07c24, 0x8c9094 } },
    // kind, size, tall, strips, bulge, pattern, times, ropes, basket, many, people, lit, any, fins, wind
    { "hot air balloon", 17, { 0, 16, 1.12f, 18, .6f, 1, 9, 3, 1.5f, 1, 3, 0, .85f, 0, 0 }, { 0xc83c30, 0xf0c040, 0x9c7444 } },
    { "rainbow balloon", 17, { 0, 18, 1.1f, 21, .6f, 6, 7, 3.2f, 1.6f, 1, 4, 0, 0, 0, 0 }, { 0xc83c30, 0x4c3c8c, 0x9c7444 } },
    { "zigzag balloon", 17, { 0, 15, 1.2f, 20, .7f, 3, 5, 3, 1.4f, 1, 2, 0, .6f, 0, 0 }, { 0x2f6cae, 0xf2ead8, 0x8c643c } },
    { "spiral balloon", 17, { 0, 17, 1.06f, 24, .5f, 5, 2, 3, 1.6f, 1, 3, 0, .6f, 0, 0 }, { 0xe8a428, 0x6c2c48, 0x9c7444 } },
    { "glowing balloon", 17, { 0, 17, 1.12f, 18, .6f, 2, 3, 3, 1.5f, 1, 3, 1, .8f, 0, 0 }, { 0xe06c2c, 0xf0d060, 0x9c7444 } },
    { "gas balloon", 17, { 2, 12, 1, 16, .15f, 0, 1, 7, 1.5f, 12, 2, 0, 0, 0, 0 }, { 0xd8b878, 0xb04c34, 0x8c643c } },
    { "blimp", 17, { 1, 55, 3.8f, 16, .1f, 1, 2, 0, 9, 2, 0, 1, 0, 1, 0 }, { 0xdcdfe2, 0x2c5c9c, 0x54606c } },
    { "great airship", 17, { 1, 200, 7, 24, .05f, 0, 1, 0, 24, 6, 0, 1, 0, 1.1f, 0 }, { 0xb4b8b8, 0x8c3028, 0x8c9094 } },
    { "weather balloon", 17, { 3, 2, 1.1f, 12, 0, 0, 1, 7, 0, 1, 0, 0, 0, 0, 0 }, { 0xf0ece4, 0xf0ece4, 0xa0a4a8 } },
    { "bunch of balloons", 17, { 3, .34f, 1.15f, 12, 0, 1, 1, 1.5f, 0, 9, 0, 0, 1, 0, .15f }, { 0xd03a34, 0xf0c038, 0xa0a4a8 } },
    { "kite", 17, { 4, 1.3f, 1, 6, 0, 1, 1, 5, 0, 8, 0, 0, 0, 0, 0 }, { 0xd84c30, 0xf0c040, 0xa0a4a8 } },
    { "parachute", 17, { 5, 8.5f, .55f, 20, .7f, 1, 10, 6, 0, 1, 1, 0, 0, 0, .2f }, { 0xf0ece0, 0xe07028, 0x7c6c4c } },
    { "supply drop", 17, { 5, 11, .55f, 24, .7f, 0, 1, 8, 0, 1, 0, 0, 0, 0, .1f }, { 0x9c9468, 0xe07028, 0x8c6c44 } },
    { "sky lantern", 17, { 6, .8f, .8f, 8, .1f, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0 }, { 0xf0b468, 0xe07028, 0x7c6c4c } },
    { "flying saucer", 17, { 7, 14, .5f, 12, 0, 0, 1, 0, 0, 24, 0, 1, 0, 0, 0 }, { 0xa8b0b4, 0x7c868c, 0x8c9094 } },
    // how many, span, in a, apart, disorder, up and down, wings, own beat, neck, tail, wide
    { "geese in a V", 18, { 17, 1.6f, 0, 1.6f, .15f, 1.5f, .1f, .8f, 1, .25f, 1 }, { 0x7c6c58, 0x2c2826, 0x26221e } },
    { "gulls", 18, { 11, 1.2f, 2, 2.4f, .6f, 5, .2f, .45f, .25f, .3f, .8f }, { 0xecebe6, 0x4c5054, 0xe0a83c } },
    { "crows circling", 18, { 22, .95f, 3, 2, .7f, 6, .1f, .8f, .25f, .5f, 1.2f }, { 0x222226, 0x161618, 0x2c2c2e } },
    { "eagle", 18, { 1, 2.1f, 2, 1, 0, 0, .16f, 0, .2f, .55f, 1.5f }, { 0x5c4430, 0x2c2018, 0xe0b040 } },
    // width, depth, height, heaps, flat, bumps, towering, spreads, drawn out, rain
    { "puff of cloud", 19, { 30, .7f, .4f, 9, .8f, .7f, .3f, 0, 0, 0 }, { 0xffffff, 0xb4bfcc, 0x94a0b0 } },
    { "heaped cloud", 19, { 70, .8f, .6f, 24, .9f, .8f, .6f, 0, 0, 0 }, { 0xffffff, 0xa8b4c4, 0x8490a0 } },
    { "thunderhead", 19, { 160, .9f, 1, 30, .9f, .8f, .95f, .8f, 0, .5f }, { 0xf4f2f0, 0x7c8698, 0x4c5464 } },
    { "long flat cloud", 19, { 90, .35f, .1f, 14, .4f, .4f, 0, 0, .8f, 0 }, { 0xfcfaf6, 0xb8c2ce, 0xa0aab8 } },
    { "rain cloud", 19, { 80, .8f, .3f, 20, .8f, .7f, .2f, 0, 0, .8f }, { 0x9ca4ae, 0x666e7a, 0x4a515c } },
#include "growwaves.inc"
#include "growdeeps.inc"
#include "growspace.inc"
#include "growworks.inc"
#include "growcowtown.inc"
#include "growearth.inc"
#include "growtoken.inc"
#include "growcave.inc"
#include "growwonder.inc"
#include "growplay.inc"
#include "growmarvel.inc"
};
static const char* const WAVES[29][2] = { { "marble bust", "vaporwave" }, { "wedge sports car", "synthwave" }, { "barber pole", "barber beats" }, { "stalactites", "caves" }, { "brain coral", "under water" },
                                                  { "sunflowers", "flowers" }, { "rose bush", "bushes and climbers" }, { "saguaro", "cacti and succulents" }, { "fallen leaves", "on the ground, in the garden" }, { "chipped granite", "stones, crystals, mushrooms, columns" }, { "cottage", "buildings, roads, machines, in the air" },
                                                  { "moon rocket", "spacecraft" }, { "glass dome", "space bases" }, { "asteroid", "asteroids and alien life" },
                                                  { "refinery", "industry" }, { "cooling towers", "energy" }, { "assembly line", "manufacturing" }, { "suburban house", "homes and gardens" }, { "tetrahedron", "geometry" }, { "Tarrant County Courthouse", "Fort Worth" }, { "Earth, 1 to 100,000", "the Earth" }, { "ball tree", "pieces of the styles" }, { "rock ledge", "cave walls and floors" }, { "travertine pools", "wonders of nature" }, { "canal lock", "great works" }, { "chairlift", "on the ski slope" }, { "bent steel plates", "sculptures" }, { "graffiti piece", "graffiti" }, { "crown of stone petals", "beyond nature" } }; // where each begins, its heading
static const int NPRESET = sizeof PRESETS / sizeof PRESETS[0];
static Made madeOf(const Preset& p, u32 seed = 7) {
    Made q;
    memset((void*)&q, 0, sizeof q);
    q.kind = p.kind;
    q.seed = seed;
    memcpy(q.v, p.v, sizeof q.v);
    for (int i = 0; i < 3; i++) q.c[i] = V((p.c[i] >> 16 & 255) / 255.0f, (p.c[i] >> 8 & 255) / 255.0f, (p.c[i] & 255) / 255.0f);
    return q;
}
static const Preset* preset(const std::string& name) {
    for (const Preset& p : PRESETS)
        if (name == p.name) return &p;
    return 0;
}
static Made roadPoles() { return madeOf(*preset("telephone poles")); }
#include "growrides.h"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
static const Preset& firstOf(int kind) {
    for (const Preset& p : PRESETS)
        if (p.kind == kind) return p;
    return PRESETS[0];
}

// ---- a recipe as a name: grow:tree/7/13/1.05/.../5d4a38/4f7434/7d9440
static std::string nameOf(const Made& q, bool fine = true) {
    const Kind& k = KINDS[q.kind];
    std::string o = std::string(fine ? "grow:" : "grew:") + k.id + "/" + std::to_string(q.seed);
    char b[40];
    for (int i = 0; i < k.n; i++) {
        snprintf(b, sizeof b, "/%.4g", q.v[i]);
        o += b;
    }
    for (vec3 c : q.c) {
        auto e = [](float x) { return (u32)(clampf(x, 0, 1) * 255 + .5f); };
        snprintf(b, sizeof b, "/%06x", e(c.x) << 16 | e(c.y) << 8 | e(c.z));
        o += b;
    }
    return o;
}
static bool isGrown(const std::string& name) { return !name.compare(0, 5, "grow:") || !name.compare(0, 5, "grew:"); }
static bool parse(const std::string& name, Made& q) {
    if (!isGrown(name)) return false;
    std::vector<std::string> w(1);
    for (size_t i = 5; i < name.size(); i++)
        if (name[i] == '/') w.push_back("");
        else w.back() += name[i];
    int kind = -1;
    for (int i = 0; i < NKIND; i++)
        if (w[0] == KINDS[i].id) kind = i;
    if (kind < 0 || w.size() < 5) return false;
    q = madeOf(firstOf(kind));
    const Kind& k = KINDS[kind];
    q.seed = (u32)strtoul(w[1].c_str(), 0, 10);
    int have = tmin((int)w.size() - 5, k.n); // written before a knob was added: that one stays as it was meant
    for (int i = 0; i < have; i++) {
        float f = strtof(w[2 + i].c_str(), 0);
        q.v[i] = f == f ? clampf(f, k.k[i].lo, k.k[i].hi) : k.k[i].lo;
        if (k.k[i].step >= 1) q.v[i] = floorf(q.v[i] + .5f);
    }
    for (int i = 0; i < 3; i++) {
        u32 c = (u32)strtoul(w[w.size() - 3 + i].c_str(), 0, 16);
        q.c[i] = V((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f);
    }
    return true;
}
static std::string label(const std::string& name) { // what to call a model where people read it
    Made q;
    if (!parse(name, q)) return name;
    for (const Preset& p : PRESETS)
        if (p.kind == q.kind && nameOf(madeOf(p, q.seed)) == nameOf(q)) return p.name;
    return KINDS[q.kind].name;
}
static void surprise(Made& q, u32 seed) { // something else of the same kind
    Rng r(seed, 3);
    const Kind& k = KINDS[q.kind];
    q.seed = seed % 100000;
    for (int i = 0; i < k.n; i++) {
        const Knob& a = k.k[i];
        if (r() < .35f) continue;
        if (a.words) {
            if (r() < .35f) q.v[i] = floorf(r(a.lo, a.hi + .999f));
        } else if (a.lo > 0 && a.hi / a.lo > 8) q.v[i] *= powf(2, r(-.8f, .8f)); // sizes go by halves and doubles
        else q.v[i] += r(-.22f, .22f) * (a.hi - a.lo);
        q.v[i] = clampf(a.step >= 1 ? floorf(q.v[i] + .5f) : q.v[i], a.lo, a.hi);
    }
    for (int i = 1; i < 3; i++) {
        vec3 c = q.c[i];
        if (r() < .3f) c = r() < .5f ? V(c.y, c.x, c.z) : V(c.z, c.x, c.y);
        q.c[i] = V(clampf(c.x * r(.75f, 1.25f), 0, 1), clampf(c.y * r(.75f, 1.25f), 0, 1), clampf(c.z * r(.75f, 1.25f), 0, 1));
    }
}

// ---- where they are kept
typedef std::shared_ptr<const std::vector<Vtx>> VtxP;
struct Verts { // triangles that stay put for as long as this is held
    const Vtx* p;
    u32 n;
    VtxP hold;
};
struct Shop {
    std::mutex m;
    std::map<std::string, int> ids;
    struct Data {
        VtxP v;
        u64 used = 0;
        bool loose = false; // made for one spot: it cannot be grown again from its name, so it stays until it is handed back
    };
    std::deque<std::pair<double, int>> goneLoose;
    std::map<u64, std::weak_ptr<int>> loose; // by what they are made of
    std::vector<Data> data; // one for each number a model can have
    std::deque<std::pair<double, int>> gone;
    u64 clock = 0;
    size_t held = 0, most = 9000000;
    int first = 0; // the number of the first grown one
    int regrown = 0;
};
static Shop& shop() {
    static Shop s;
    return s;
}
static double secs() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static void open() { // once every fixed model is in the library. From here on it never moves in memory
    Library& l = lib();
    l.n = (int)l.m.size();
    shop().first = l.n;
    l.m.resize(65000);
    shop().data.resize(l.m.size());
}
static VtxP growNow(const Made& q, bool fine) {
    Mold m;
    m.keep = false;
    KINDS[q.kind].make(q, m, fine);
    auto v = std::make_shared<std::vector<Vtx>>();
    v->swap(m.v);
    v->shrink_to_fit();
    return v;
}
static void trim() { // with the lock held: let go of what nobody asked for lately
    Shop& s = shop();
    while (s.held > s.most) {
        int old = -1;
        for (int i = s.first; i < lib().n; i++)
            if (s.data[i].v && !s.data[i].loose && s.data[i].used != s.clock && (old < 0 || s.data[i].used < s.data[old].used)) old = i;
        if (old < 0) return;
        s.held -= s.data[old].v->size();
        s.data[old].v.reset();
    }
}
static int list(const std::string& name, const VtxP& v) { // with the lock held
    Shop& s = shop();
    int id = -1;
    if (!s.gone.empty() && s.gone.front().first + 30 < secs()) {
        id = s.gone.front().second;
        s.gone.pop_front();
    } else if (!s.goneLoose.empty() && s.goneLoose.front().first + 5 < secs()) {
        id = s.goneLoose.front().second;
        s.goneLoose.pop_front();
    } else if (lib().n < (int)lib().m.size())
        id = lib().n;
    if (id < 0) return -1;
    MeshDef& d = lib().m[id];
    d.name = name;
    d.first = 0;
    d.count = (u32)v->size();
    d.reach = 0;
    for (const Vtx& q : *v) d.reach = tmax(d.reach, len(V(q.p[0], q.p[1], q.p[2])));
    d.far_ = -1;
    d.grown = true;
    d.tiny = 0;
    d.earth = 0;
    d.big = false;
    Made q;
    if (!name.compare(4, 7, ":earth/") && parse(name, q)) {
        const EarthIs e = earthIs(q);
        d.earth = e.code;
        d.mid = e.mid;
        d.big = e.big;
        d.tall = q.v[EA_TALL], d.cloudy = q.v[EA_CLOUDS];
    }
    d.gen++;
    if (s.data[id].v) s.held -= s.data[id].v->size();
    s.data[id].v = v;
    s.data[id].loose = false;
    s.data[id].used = ++s.clock;
    s.held += v->size();
    s.ids[name] = id;
    if (id == lib().n) lib().n++;
    trim();
    return id;
}
// The number of a grown model, which is grown now if there is none like it. fresh: it did not exist before.
static int meshOf(const Made& q0, bool* fresh = 0) {
    Made q;
    if (fresh) *fresh = false;
    if (!parse(nameOf(q0), q)) return 0;
    Shop& s = shop();
    std::string name = nameOf(q);
    {
        std::lock_guard<std::mutex> k(s.m);
        auto it = s.ids.find(name);
        if (it != s.ids.end()) return it->second;
    }
    VtxP a = growNow(q, true), b = growNow(q, false);
    std::lock_guard<std::mutex> k(s.m);
    auto it = s.ids.find(name);
    if (it != s.ids.end()) return it->second;
    int id = list(name, a);
    if (id < 0) return 0; // 65000 models in one sitting
    lib().m[id].far_ = list(nameOf(q, false), b);
    if (q.kind == K_FLOWER) lib().m[id].tiny = tmin(q.v[FO_HEAD], .2f);
    if (q.kind == K_NOOK) { // small stuff goes where it is no more than a speck
        const int w = (int)q.v[NO_WHAT];
        const float k = w == NK_GRAVEL ? .030f : w == NK_SHROOMS || w == NK_POPCORN || w == NK_TWIST || w == NK_PEARLS || w == NK_FLOWERS ? .07f : w == NK_RUBBLE || w == NK_BROKEN ? .11f : 0;
        lib().m[id].tiny = q.v[NO_SIZE] * k;
    }
    if (fresh) *fresh = true;
    return id;
}
static void retire(int id) { // it was only passed through while a knob was being dragged. Its number is used again half a minute later
    Shop& s = shop();
    std::lock_guard<std::mutex> k(s.m);
    if (id < s.first || !s.ids.count(lib().m[id].name)) return;
    int two[2] = { id, lib().m[id].far_ };
    for (int i : two)
        if (i >= 0) {
            s.ids.erase(lib().m[i].name);
            s.gone.push_back(std::make_pair(secs(), i));
        }
}
// A model for one spot only. key says what it is made of: whoever asks for the same gets the same one. Its number is free again once
// nobody holds on to what this returns. Null when there is nothing in it.
static std::shared_ptr<int> looseMesh(u64 key, const std::function<void(Mold&, bool)>& make) {
    Shop& s = shop();
    {
        std::lock_guard<std::mutex> k(s.m);
        auto it = s.loose.find(key);
        if (it != s.loose.end())
            if (auto h = it->second.lock()) return h;
    }
    VtxP v[2];
    for (int i = 0; i < 2; i++) {
        Mold m;
        m.keep = false;
        make(m, i == 0);
        v[i] = std::make_shared<std::vector<Vtx>>(m.v);
    }
    if (v[0]->empty()) return std::shared_ptr<int>();
    std::lock_guard<std::mutex> k(s.m);
    char nm[40];
    snprintf(nm, sizeof nm, "laid:%016llx", (unsigned long long)key);
    int a = list(nm, v[0]);
    if (a < 0) return std::shared_ptr<int>();
    s.data[a].loose = true;
    nm[0] = 'L';
    int b = list(nm, v[1]);
    if (b >= 0) s.data[b].loose = true;
    lib().m[a].far_ = b;
    std::shared_ptr<int> h(new int(a), [key, a, b](int* p) {
        delete p;
        Shop& q = shop();
        std::lock_guard<std::mutex> g(q.m);
        auto it = q.loose.find(key);
        if (it != q.loose.end() && it->second.expired()) q.loose.erase(it);
        int two[2] = { a, b };
        for (int i : two)
            if (i >= 0) {
                q.data[i].loose = false;
                auto n = q.ids.find(lib().m[i].name);
                if (n != q.ids.end() && n->second == i) q.ids.erase(n);
                q.goneLoose.push_back(std::make_pair(secs(), i));
            }
    });
    s.loose[key] = h;
    return h;
}
static Verts vertsOf(int mesh) {
    const MeshDef& d = lib().m[mesh];
    if (!d.grown) {
        Verts o = { lib().v.data() + d.first, d.count, VtxP() };
        return o;
    }
    Shop& s = shop();
    std::string name;
    {
        std::lock_guard<std::mutex> k(s.m);
        Shop::Data& e = s.data[mesh];
        if (e.v) {
            e.used = ++s.clock;
            Verts o = { e.v->data(), (u32)e.v->size(), e.v };
            return o;
        }
        name = d.name;
    }
    Made q;
    VtxP v = parse(name, q) ? growNow(q, name[3] == 'w' && name[2] == 'o') : std::make_shared<std::vector<Vtx>>();
    std::lock_guard<std::mutex> k(s.m);
    if (!s.data[mesh].v) {
        s.data[mesh].v = v;
        s.held += v->size();
        s.regrown++;
    }
    s.data[mesh].used = ++s.clock;
    trim();
    Verts o = { v->data(), (u32)v->size(), v };
    return o;
}
} // namespace grow

static int grownMesh(const std::string& name) {
    grow::Made q;
    return grow::parse(name, q) ? grow::meshOf(q) : -1;
}
