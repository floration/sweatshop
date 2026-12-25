// growwire.h - masts and wires grown from knobs. Included by grow.h, inside its namespace, after growroad.h.
// A mast stands by itself: radio masts, cell towers, relay towers, dishes. A line is poles or pylons with wires between them; the Road
// tool and the Roads node string one over the land (wires.h), and as an object it is a few poles in a row.
#pragma once

enum { K_MAST = 12, K_LINE = 13 }; // their places among the kinds
static const char* const BUILT[] = { "lattice, three legs", "lattice, four legs", "tube" };
static const char* const FOOT[] = { "nothing", "cabinet", "hut", "fenced yard" };
static const char* const POLES[] = { "wooden pole", "concrete pole", "steel tube", "two poles", "lattice pylon", "chairlift", "gondola lift" };

static bool isLine(const Made& q) { return q.kind == K_LINE; }
static bool isLaid(const Made& q) { return q.kind == K_ROAD || q.kind == K_LINE; }
// Something long and thin. Its normals point straight away from its middle and it remembers how thick it is, so that mesh.vert can keep it
// a pixel wide from any distance: a wire that is thinner than that would fall apart into dots.
static void rod(Mold& m, vec3 a, vec3 b, float ra, float rb, int n, vec3 col, bool cap = false) {
    if (len(b - a) < 1e-3f) return;
    vec3 f = norm(b - a), s = norm(fabsf(f.y) < .9f ? cross(f, V(0, 1, 0)) : cross(f, V(1, 0, 0))), t = cross(f, s);
    auto put = [&](vec3 mid, vec3 d, float r) {
        m.tri(mid + d * r, mid, mid, col, d); // only for how it packs a color
        Vtx v = m.v[m.v.size() - 3];
        m.v.resize(m.v.size() - 3);
        vec3 p = mid + d * r;
        float at[3] = { p.x, p.y, p.z }, to[3] = { d.x, d.y, d.z };
        for (int k = 0; k < 3; k++) v.p[k] = at[k], v.n[k] = (int8_t)(to[k] * 127);
        v.n[3] = r > 0 && r < .5f ? (int8_t)-tmax(1, (int)(r * 254 + .5f)) : (int8_t)0;
        m.v.push_back(v);
    };
    for (int i = 0; i < n; i++) {
        float p = 2 * PI * i / n, q = 2 * PI * ((i + 1) % n) / n;
        vec3 d0 = s * cosf(p) + t * sinf(p), d1 = s * cosf(q) + t * sinf(q);
        put(a, d0, ra), put(a, d1, ra), put(b, d1, rb);
        put(a, d0, ra), put(b, d1, rb), put(b, d0, rb);
        if (cap) put(b, f, 0), put(b, d0, rb), put(b, d1, rb);
    }
}
static void bar(Mold& m, vec3 a, vec3 b, float r, int n, vec3 col) { rod(m, a, b, r, r, n, col); }
static void brick(Mold& m, vec3 c, vec3 x, vec3 y, vec3 z, vec3 col) { // from its middle, half its size each way
    vec3 e[3] = { x, y, z };
    for (int k = 0; k < 3; k++)
        for (int two = 0; two < 2; two++) {
            vec3 o = e[k] * (two ? 1.0f : -1.0f), a = e[(k + 1) % 3], b = e[(k + 2) % 3];
            m.quad(c + o - a - b, c + o + a - b, c + o + a + b, c + o - a + b, col * (k == 1 ? (two ? 1.06f : .6f) : .92f), o);
        }
}
// Legs with braces across them. at(leg, t): where a leg is, t from 0 at the foot to 1 on top.
template <class F, class C> static void lattice(Mold& m, bool fine, int legs, int n, float r, F at, C paint) {
    for (int i = 0; i < n; i++) {
        float t0 = i / (float)n, t1 = (i + 1) / (float)n;
        vec3 col = paint((t0 + t1) * .5f);
        for (int l = 0; l < legs; l++) {
            vec3 a = at(l, t0), b = at(l, t1), c = at((l + 1) % legs, t0), d = at((l + 1) % legs, t1);
            bar(m, a, b, r * 1.6f, fine ? 4 : 3, col);
            bar(m, a, d, r, 3, col * .92f);
            if (fine) bar(m, c, b, r, 3, col * .88f);
            bar(m, b, d, r, 3, col * .95f);
        }
    }
}
static void dish(Mold& m, vec3 c, vec3 d, float R, bool fine, vec3 col) {
    vec3 s = norm(cross(fabsf(d.y) < .9f ? UP : V(1, 0, 0), d)), u = cross(d, s);
    int n = fine ? 16 : 8, rows = fine ? 4 : 2;
    auto P = [&](int i, int j, float back) {
        float a = 2 * PI * i / n, k = j / (float)rows;
        return c + (s * cosf(a) + u * sinf(a)) * (R * k) + d * (R * (.34f * k * k - back));
    };
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < n; i++)
            for (int two = 0; two < 2; two++) {
                float b = two ? .05f : 0;
                vec3 o = two ? -d : d, k = col * (two ? .72f : 1.04f - .05f * j);
                if (j) m.quad(P(i, j, b), P(i + 1, j, b), P(i + 1, j + 1, b), P(i, j + 1, b), k, o);
                else m.tri(P(i, 0, b), P(i, 1, b), P(i + 1, 1, b), k, o);
            }
    vec3 f = c + d * (R * .85f); // what it looks into
    for (int i = 0; i < 3; i++) bar(m, P(i * n / 3, rows, 0), f, tmax(.012f, R * .012f), 3, col * .6f);
    m.ball(f, V(1, 1, 1) * tmax(.05f, R * .06f), fine ? 6 : 4, fine ? 4 : 2, col * .5f, 0, 1);
}

// ---- masts
enum { MA_H, MA_W, MA_BUILT, MA_NARROW, MA_STEPS, MA_LEAN, MA_GUYS, MA_REACH, MA_DECKS, MA_FOOT, MA_SPIKE, MA_RINGS, MA_PANELS, MA_DISHES, MA_DISH, MA_RODS, MA_BIG, MA_BANDS, MA_LIGHTS, MA_PINE };
static const Knob MAST[] = {
    { "height, m", 2, 180, .5f, 0, 0 },
    { "width at the foot, m", .1f, 20, .05f, 0, 0 },
    { "built as", 0, 2, 1, 0, BUILT },
    { "narrower on top", 0, .95f, .01f, 0, 0 },
    { "sections", 3, 40, 1, 0, 0 },
    { "lean", 0, 1, .01f, 0, 0 },
    { "wires that hold it", 0, 6, 1, "around it", 0 },
    { "how far out they go", .15f, 1, .01f, 0, 0 },
    { "platforms", 0, 4, 1, 0, 0 },
    { "at its foot", 0, 3, 1, 0, FOOT },
    { "tip, m", 0, 30, .1f, "what it carries", 0 },
    { "rings of cell antennas", 0, 4, 1, 0, 0 },
    { "antennas in a ring", 2, 12, 1, 0, 0 },
    { "small dishes", 0, 12, 1, 0, 0 },
    { "size of a dish, m", .3f, 5, .05f, 0, 0 },
    { "rods and combs", 0, 12, 1, 0, 0 },
    { "one big dish, m", 0, 40, .1f, 0, 0 },
    { "stripes", 0, 14, 1, "looks", 0 },
    { "warning lights", 0, 6, 1, 0, 0 },
    { "dressed up as a pine", 0, 1, .01f, 0, 0 },
};
static vec3 mastAt(const Made& q, float t) { return V(q.v[MA_LEAN] * q.v[MA_H] * .22f * t * t, q.v[MA_H] * t, q.v[MA_LEAN] * q.v[MA_H] * .08f * t * t); }
static float mastWide(const Made& q, float t) { return q.v[MA_W] * .5f * lerpf(1, 1 - q.v[MA_NARROW], 1 - powf(1 - t, 1.6f)); }
static vec3 mastLight(const Made& q, int i) { // where warning light number i is
    int n = (int)q.v[MA_LIGHTS];
    if (!i) return mastAt(q, 1) + UP * (tmax(q.v[MA_SPIKE], q.v[MA_BIG]) + .25f);
    float t = 1 - i / (float)n;
    return mastAt(q, t) + round_(q.seed % 7 + i * PI) * (mastWide(q, t) + .25f);
}
static void mast(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    Rng r(q.seed);
    const float H = v[MA_H], thin = 1, dp = tmin(1.2f, H * .05f + .25f), spin = r(0, 2 * PI), W0 = v[MA_W] * .5f;
    const int built = (int)(v[MA_BUILT] + .5f), bands = (int)v[MA_BANDS];
    const vec3 steel = q.c[0] * r(.94f, 1.05f), CEMENT = V(.60f, .59f, .56f), DARK = V(.24f, .25f, .27f);
    auto axis = [&](float t) { return mastAt(q, t); };
    auto wide = [&](float t) { return tmax(.03f, mastWide(q, t)); };
    auto paint = [&](float t) { return bands && ((int)(t * bands) & 1) == 0 ? q.c[1] : steel; };
    const float br = clampf(W0 * .022f + H * .0004f, .014f, .30f) * thin;
    if (built < 2) {
        int legs = built ? 4 : 3, n = fine ? tmax((int)v[MA_STEPS], bands) : tmax(2, tmin(9, tmax((int)v[MA_STEPS] / 3, bands)));
        lattice(m, fine, legs, n, br, [&](int l, float t) { return axis(t) + round_(spin + l * 2 * PI / legs) * wide(t); }, paint);
        for (int l = 0; l < legs; l++) {
            vec3 d = round_(spin + l * 2 * PI / legs), c = d * wide(0);
            float k = tmax(.12f, W0 * .12f);
            brick(m, c - UP * (dp * .5f - .08f), d * k, UP * (dp * .5f + .08f), V(-d.z, 0, d.x) * k, CEMENT);
        }
        if (fine && wide(1) > .12f)
            for (int i = 0; i < 2; i++) { // a ladder up the middle
                float o = i ? .16f : -.16f;
                bar(m, V(o, 0, 0), axis(1) + V(o, 0, 0), .015f, 3, steel * .8f);
            }
    } else {
        int n = tmax(fine ? 6 : 3, bands);
        for (int i = 0; i < n; i++) {
            float a = i / (float)n, b = (i + 1) / (float)n;
            rod(m, axis(a), axis(b), wide(a), wide(b), fine ? 12 : 6, paint((a + b) * .5f), i == n - 1);
            if (fine && i && W0 > .15f) m.tube(axis(a) - UP * .05f, axis(a) + UP * .05f, wide(a) * 1.12f, wide(a) * 1.12f, 12, steel * .85f);
        }
        m.tube(-UP * dp, UP * .12f, W0 * 1.7f + .08f, W0 * 1.7f + .08f, fine ? 10 : 6, CEMENT);
        if (fine && W0 > .2f)
            for (int i = 0; i < (int)tmin(60.0f, H / .5f); i++) { // rungs
                float t = (i + .5f) / tmin(60.0f, H / .5f);
                vec3 o = axis(t) + round_(spin) * wide(t);
                bar(m, o - V(-sinf(spin), 0, cosf(spin)) * .2f, o + V(-sinf(spin), 0, cosf(spin)) * .2f, .02f, 3, steel * .75f);
            }
    }
    const int guys = (int)v[MA_GUYS];
    for (int j = 0; guys && j < 3; j++) {
        vec3 d = round_(spin + j * 2 * PI / 3), s = V(-d.z, 0, d.x);
        for (int k = 0; k < guys; k++) {
            float t = .96f * (k + 1) / guys, out = v[MA_REACH] * H * (guys > 2 && k < guys / 2 ? .55f : 1);
            bar(m, axis(t) + d * wide(t), d * out, (.012f + H * .00016f) * thin, 3, DARK * 1.5f);
            if (k == guys - 1 || (guys > 2 && k == guys / 2 - 1)) brick(m, d * out - UP * (dp * .4f), d * .5f, UP * (dp * .4f + .2f), s * .35f, CEMENT);
        }
    }
    for (int k = 0; k < (int)v[MA_DECKS]; k++) {
        float t = .94f - .2f * k, R = wide(t) + tmax(.6f, W0 * .35f);
        vec3 c = axis(t);
        m.tube(c - UP * .06f, c + UP * .06f, R, R, fine ? 12 : 6, steel * .72f);
        if (!fine) continue;
        for (int i = 0; i < 12; i++) {
            vec3 a = c + round_(i * PI / 6) * R, b = c + round_((i + 1) * PI / 6) * R;
            bar(m, a, a + UP * 1.1f, .022f, 3, steel);
            bar(m, a + UP * 1.1f, b + UP * 1.1f, .022f, 3, steel);
            bar(m, a + UP * .55f, b + UP * .55f, .016f, 3, steel);
        }
    }
    const float spike = v[MA_SPIKE];
    if (spike > .05f) {
        vec3 a = axis(1), b = a + UP * (spike * .45f), c = a + UP * spike;
        float k = clampf(spike * .02f, .02f, .3f);
        rod(m, a, b, k * thin, k * .7f * thin, fine ? 8 : 4, bands ? q.c[1] : steel);
        rod(m, b, c, k * .5f * thin, k * .25f * thin, fine ? 6 : 3, bands ? V(.92f, .92f, .9f) : steel, true);
    }
    const int rings = (int)v[MA_RINGS], each = (int)v[MA_PANELS];
    for (int k = 0; k < rings; k++) {
        float tall = clampf(H * .065f, .5f, 2.4f), t = tmax(.1f, 1 - (tall * .6f + k * tall * 1.5f) / H), R = wide(t) + clampf(H * .02f, .25f, .9f);
        vec3 c = axis(t);
        for (int i = 0; i < each; i++) {
            vec3 d = round_(spin + (i + k * .5f) * 2 * PI / each), s = V(-d.z, 0, d.x), e = c + round_(spin + (i + 1 + k * .5f) * 2 * PI / each) * R;
            brick(m, c + d * (R + tall * .06f) - UP * (tall * .03f), s * (tall * .085f), UP * (tall * .5f) + d * (tall * -.03f), d * (tall * .045f), q.c[2]);
            for (int two = 0; two < 2; two++) {
                float y = two ? tall * .32f : tall * -.32f;
                if (!fine && two) continue;
                bar(m, c + UP * y, c + d * R + UP * y, .025f * thin, 3, steel * .8f);
                if (each > 2) bar(m, c + d * R + UP * y, e + UP * y, .03f * thin, 3, steel * .85f);
            }
            if (fine) brick(m, c + d * (R - .14f) - UP * (tall * .2f), s * .1f, UP * .2f, d * .07f, q.c[2] * .8f); // the radio behind it
        }
    }
    for (int i = 0; i < (int)v[MA_DISHES]; i++) {
        float R = v[MA_DISH] * .5f * r(.65f, 1), t = tmax(.12f, .93f - (rings ? .16f : 0) - i * tmin(.075f, .8f / v[MA_DISHES]));
        vec3 d = round_(spin + i * GOLD), c = axis(t) + d * (wide(t) + R * .25f + .12f);
        dish(m, c, d, R, fine, q.c[2]);
        bar(m, axis(t), c, tmax(.03f, R * .07f) * thin, fine ? 5 : 3, steel * .8f);
    }
    for (int i = 0; i < (int)v[MA_RODS]; i++) {
        float t = .985f - i * tmin(.055f, .5f / v[MA_RODS]), L = clampf(H * .08f, .7f, 4.5f), an = spin + i * GOLD;
        vec3 d = round_(an), s = V(-d.z, 0, d.x), a = axis(t), e = a + d * (wide(t) + L * (i & 1 ? .22f : 1));
        bar(m, a, e, .022f * thin, 3, steel);
        if (i & 1) {
            bar(m, e - UP * (L * .15f), e + UP * (L * .85f), .028f * thin, fine ? 5 : 3, V(.9f, .9f, .88f));
            continue;
        }
        for (int k = 0; k < (fine ? 7 : 4); k++) { // a comb: shorter toward the front
            float u = k / (fine ? 6.0f : 3.0f);
            vec3 c = mix(a + d * wide(t), e, .12f + .86f * u);
            bar(m, c - s * (L * lerpf(.34f, .18f, u)), c + s * (L * lerpf(.34f, .18f, u)), .012f * thin, 3, steel * 1.1f);
        }
    }
    if (v[MA_BIG] > .2f) {
        float R = v[MA_BIG] * .5f, el = r(.55f, 1.0f);
        vec3 d = round_(spin) * cosf(el) + UP * sinf(el), s = V(-sinf(spin), 0, cosf(spin)), u = cross(d, s), hub = axis(1) + UP * (R * .62f) - d * (R * .1f);
        dish(m, hub + d * (R * .12f), d, R, fine, q.c[2]);
        for (int g = 0; g < 2; g++) {
            vec3 k = s * (g ? R * .32f : -R * .32f);
            bar(m, axis(1) + k * .8f, hub + k, R * .05f + .02f, fine ? 6 : 3, steel);
        }
        bar(m, hub - s * (R * .36f), hub + s * (R * .36f), R * .07f + .02f, fine ? 8 : 4, steel);
        for (int i = 0; i < (fine ? 10 : 5); i++) { // ribs behind it
            float a = 2 * PI * i / (fine ? 10 : 5);
            bar(m, hub - d * (R * .12f), hub + d * (R * .23f) + (s * cosf(a) + u * sinf(a)) * (R * .74f), R * .014f + .01f, 3, steel * .8f);
        }
        m.tube(axis(1) - UP * .1f, axis(1) + UP * (R * .08f), R * .34f, R * .30f, fine ? 12 : 6, steel * .9f);
    }
    const int foot = (int)(v[MA_FOOT] + .5f);
    if (foot) {
        vec3 d = round_(spin + 1.1f), s = V(-d.z, 0, d.x);
        float hx = foot == 1 ? .45f : 1.5f, hy = foot == 1 ? .85f : 1.3f, hz = foot == 1 ? .35f : 1.15f, off = W0 + hz + .9f;
        vec3 c = d * off, box = foot == 1 ? V(.66f, .69f, .67f) : V(.72f, .68f, .60f);
        brick(m, c - UP * (dp * .5f - .06f), s * (hx + .2f), UP * (dp * .5f + .06f), d * (hz + .2f), CEMENT);
        brick(m, c + UP * (hy + .1f), s * hx, UP * hy, d * hz, box);
        if (foot > 1) brick(m, c + UP * (hy * 2 + .16f), s * (hx + .18f), UP * .08f, d * (hz + .18f), DARK * 1.5f);
        if (fine) brick(m, c + d * hz + UP * (foot == 1 ? hy : 1.1f), s * (foot == 1 ? hx * .8f : .45f), UP * (foot == 1 ? hy * .8f : 1), d * .03f, box * .7f);
        if (foot > 1) bar(m, c + UP * (hy * 2 + .1f) - d * hz, axis(.0f) + UP * (hy * 2 + .1f), .05f, 3, DARK);
        if (foot == 3) {
            float e = off + hz + 1.4f;
            for (int k = 0; k < 4; k++) {
                vec3 o = k & 1 ? s : d, w = k & 1 ? d : s;
                if (k > 1) o = -o;
                int n = fine ? tmax(2, tmin(12, (int)(2 * e / 2.4f))) : 2;
                for (int i = 0; i < n; i++) {
                    vec3 a = o * e + w * lerpf(-e, e, i / (float)n), b = o * e + w * lerpf(-e, e, (i + 1) / (float)n);
                    bar(m, a - UP * dp, a + UP * 2.1f, .035f * thin, 3, steel * .8f);
                    for (int j = 0; j < (fine ? 4 : 2); j++) bar(m, a + UP * (fine ? .15f + j * .62f : .7f + j * 1.2f), b + UP * (fine ? .15f + j * .62f : .7f + j * 1.2f), .012f * thin, 3, steel * .85f);
                    if (fine) bar(m, a + UP * .15f, b + UP * 2, .01f, 3, steel * .8f), bar(m, b + UP * .15f, a + UP * 2, .01f, 3, steel * .8f);
                }
            }
        }
    }
    if (v[MA_PINE] > .01f) {
        int n = (int)(v[MA_PINE] * (fine ? 230 : 44));
        for (int i = 0; i < n; i++) {
            float t = lerpf(.26f, 1.02f, (i + .5f) / n), L = H * (.17f * (1 - t) + .045f) * r(.75f, 1.15f);
            vec3 d = round_(i * GOLD), a = axis(t), col = V(.16f, .29f, .15f) * r(.8f, 1.35f);
            m.leaf(a, a + d * (L * .55f) + UP * (L * .06f), a + d * L - UP * (L * .16f), L * (fine ? .20f : .42f), col);
        }
    }
    m.glow = true;
    for (int i = 0; i < (int)v[MA_LIGHTS]; i++) m.ball(mastLight(q, i), V(1, 1, 1) * clampf(H * .003f, .06f, .3f), fine ? 6 : 4, fine ? 4 : 2, V(1, .16f, .10f), 0, 1, 0);
    m.glow = false;
}

// ---- lines
enum { LN_H, LN_W, LN_KIND, LN_ARMS, LN_ARM, LN_N, LN_INS, LN_TOP, LN_CABLES, LN_SAG, LN_THICK, LN_BALLS, LN_EVERY, LN_CAN, LN_CROOK, LN_WORN, LN_BIRDS, LN_CLEAR, LN_POLES, LN_BEND };
static const Knob LINE[] = {
    { "height, m", 4, 80, .1f, 0, 0 },
    { "thick at the foot, m", .1f, 16, .01f, 0, 0 },
    { "stands on", 0, 6, 1, 0, POLES },
    { "arms", 0, 5, 1, "arms", 0 },
    { "length of an arm, m", .2f, 16, .05f, 0, 0 },
    { "wires on each", 1, 8, 1, 0, 0 },
    { "insulators, m", .05f, 5, .01f, 0, 0 },
    { "wire along the top", 0, 1, 1, "wires", NOYES },
    { "phone cables", 0, 4, 1, 0, 0 },
    { "sag", 0, .15f, .001f, 0, 0 },
    { "thick, cm", 1, 14, .1f, 0, 0 },
    { "red balls", 0, 1, .01f, 0, 0 },
    { "one pole every, m", 10, 220, 1, 0, 0 },
    { "transformers", 0, 1, .01f, "what time did", 0 },
    { "crooked", 0, 1, .01f, 0, 0 },
    { "torn wires", 0, 1, .01f, 0, 0 },
    { "birds", 0, 1, .01f, 0, 0 },
    { "clears trees within, m", 0, 30, .5f, "over the land", 0 },
    { "poles", 1, 6, 1, "as an object", 0 },
    { "bends", 0, 1, .01f, 0, 0 },
};
static float lineEvery(const Made& q) { return tmax(5.0f, q.v[LN_EVERY]); }
// How a pole of this line looks, and where its wires hang.
struct Rig {
    const Made& q;
    const float* v;
    int kind, arms, n;
    float H, L, ins, gap;
    bool hang; // the insulators hang down from the arms instead of standing on them
    Rig(const Made& made) : q(made) {
        v = q.v;
        kind = (int)(v[LN_KIND] + .5f);
        arms = (int)(v[LN_ARMS] + .5f);
        n = (int)(v[LN_N] + .5f);
        H = v[LN_H];
        L = v[LN_ARM];
        ins = tmin(v[LN_INS], H * .15f);
        hang = ins > .5f;
        gap = tmin(tmax(tmax(.6f, ins * 1.4f + .5f), H * (kind == 4 ? .12f : .06f)), H * .5f / tmax(1, arms));
    }
    float armY(int a) const { return H - (kind == 4 || (hang && v[LN_TOP] > .5f) ? gap * .7f : .2f) - a * gap; }
    float armL(int a) const { return arms < 3 ? L * (a ? 1.15f : 1) : L * (a == 0 ? .82f : a == arms - 1 ? .95f : 1.15f); }
    float across(int a, int k) const {
        if (n == 1) return armL(a) * (a & 1 ? -1 : 1);
        float x = lerpf(-1, 1, k / (n - 1.0f));
        return armL(a) * (fabsf(x) < .1f && kind != 3 ? .18f : x);
    }
    // x to the side, y up, z along. The higher up, the more a crooked pole is off
    vec3 at(const Post& p, float up, float x, float y, float z = 0) const {
        vec3 f = V(p.dx, 0, p.dz), s = V(-p.dz, 0, p.dx);
        float c = p.id ? v[LN_CROOK] * .07f * y : 0;
        x += c * (spot(p.id, 1, 70, q.seed) * 2 - 1);
        z += c * (spot(p.id, 2, 70, q.seed) * 2 - 1);
        return p.p + s * x + f * z + V(0, up * y, 0);
    }
    int count() const { return tmax(1, arms) * n + (v[LN_TOP] > .5f) + (int)v[LN_CABLES]; }
    // Wire number i leaves the pole here. flip: seen from the other end of the line
    vec3 hook(const Post& p, float up, int i, bool flip) const {
        int w = tmax(1, arms) * n;
        float g = flip ? -1.0f : 1.0f;
        if (i < w) {
            int a = i / n, k = i % n;
            if (!arms) return at(p, up, g * (v[LN_W] * .4f + .12f), H * .97f - k * tmin(.4f, H * .5f / n));
            return at(p, up, g * across(a, k), armY(a) + (hang ? -ins : ins + .1f));
        }
        if (i == w && v[LN_TOP] > .5f) return at(p, up, kind == 3 ? g * L * .55f : 0, H + .05f);
        return at(p, up, g * (v[LN_W] * .4f + .05f), H * .62f - (i - w) * tmin(.35f, H * .04f));
    }
};
static void pole(const Made& q, Mold& m, bool fine, const Post& p, vec3 org, float up) {
    Rig g(q);
    const float* v = q.v;
    const float H = g.H, W = v[LN_W] * .5f, dp = tmin(.5f + W * .5f, H * .18f), thin = 1;
    const vec3 wood = q.c[0] * (.92f + .14f * spot(p.id, 3, 70, q.seed)), metal = q.c[1], CEMENT = V(.60f, .59f, .56f);
    const vec3 Y = V(0, up, 0), S = V(-p.dz, 0, p.dx), F = V(p.dx, 0, p.dz);
    auto at = [&](float x, float y, float z = 0) { return g.at(p, up, x, y, z) - org; };
    if (g.kind == 4) {
        auto half = [&](float t) { return tmax(.12f, t < .6f ? lerpf(W, W * .32f, t / .6f) : lerpf(W * .32f, W * .16f, (t - .6f) / .4f)); };
        int n = fine ? tmax(5, tmin(12, (int)(H / 4))) : 5;
        float r = clampf(H * .0016f + W * .006f, .03f, .16f) * thin, top = H - g.gap * .15f;
        lattice(m, fine, 4, n, r, [&](int l, float t) { float w = half(t); return at(l == 0 || l == 3 ? -w : w, top * t, l < 2 ? -w : w); }, [&](float t) { return wood * (.92f + .1f * t); });
        for (int l = 0; l < 4; l++) {
            bar(m, at(l & 1 ? half(1) : -half(1), top, l & 2 ? half(1) : -half(1)), at(0, H + .05f), r, 3, wood);
            brick(m, at(l & 1 ? W : -W, -dp * .5f + .15f, l & 2 ? W : -W), S * (.25f + W * .06f), Y * (dp * .5f + .1f), F * (.25f + W * .06f), CEMENT);
        }
        for (int a = 0; a < g.arms; a++) {
            float y = g.armY(a), w = half(clampf(y / top, 0, 1)), l = g.armL(a), h = g.gap * .42f;
            for (int two = 0; two < 2; two++) {
                float e = two ? 1.0f : -1.0f;
                vec3 tip = at(e * l, y);
                for (int k = 0; k < 2; k++) bar(m, at(e * w, y, k ? w : -w), tip, r * 1.1f, 3, wood);
                bar(m, at(e * w, y + h), tip, r * 1.1f, 3, wood);
                for (int k = 1; k < (fine ? 4 : 2); k++) {
                    float u = k / (fine ? 4.0f : 2.0f), x = lerpf(w, l, u), z = w * (1 - u);
                    bar(m, at(e * x, y, -z), at(e * x, y, z), r * .7f, 3, wood * .9f);
                    bar(m, at(e * x, y, z), at(e * lerpf(w, l, u), y + h * (1 - u)), r * .7f, 3, wood * .9f);
                }
            }
        }
    } else {
        int sides = fine ? 9 : 5;
        float r1 = W * (g.kind == 2 ? .42f : .72f);
        for (int two = 0; two < (g.kind == 3 ? 2 : 1); two++) {
            float x = g.kind == 3 ? (two ? .55f : -.55f) * g.L : 0;
            for (int k = 0; k < 3; k++) { // in three stretches, so that it shows how it was put up
                float a = k ? H * k / 3 : -dp, b = H * (k + 1) / 3;
                rod(m, at(x, a), at(x, b), lerpf(W, r1, tmax(a, 0.0f) / H), lerpf(W, r1, b / H), sides, wood * (1 - .05f * k), k == 2);
            }
        }
        if (g.kind == 3) {
            float x = .55f * g.L, y0 = H * .45f, y1 = H * .78f, r = W * .45f;
            bar(m, at(-x, y0), at(x, y1), r, fine ? 5 : 3, wood * .85f);
            bar(m, at(x, y0), at(-x, y1), r, fine ? 5 : 3, wood * .85f);
        }
        for (int a = 0; a < g.arms; a++) {
            float y = g.armY(a), l = g.armL(a) + .12f;
            if (g.kind == 2) {
                for (int two = 0; two < 2; two++) rod(m, at(0, y - l * .06f), at(two ? l : -l, y), clampf(l * .05f, .05f, .3f), clampf(l * .02f, .03f, .1f), fine ? 6 : 3, wood);
                continue;
            }
            float h = clampf(l * .035f + .04f, .05f, .22f);
            vec3 c = (at(-l, y) + at(l, y)) * .5f, e = (at(l, y) - at(-l, y)) * .5f;
            brick(m, c + F * (W * .8f + h * .5f), e, Y * h, F * (h * .7f), wood * .88f);
            if (l > .5f && g.kind != 3)
                for (int two = 0; two < 2; two++) bar(m, at((two ? .55f : -.55f) * l, y, W + h * .4f), at(0, y - tmin(l * .55f, g.gap * .8f), W * .8f), .018f * thin, 3, metal);
        }
    }
    const vec3 glass = q.c[1];
    for (int i = 0; i < tmax(1, g.arms) * g.n; i++) {
        vec3 h = g.hook(p, up, i, false) - org;
        if (g.kind > 4) { // a row of rollers under the rope
            const float R = .13f, l = g.kind == 5 ? .8f : 1.3f;
            const int k = fine ? 6 : 2;
            brick(m, h - Y * (R + .10f), S * .05f, Y * .09f, F * l, wood * .8f);
            bar(m, h - Y * (R + .10f), h - Y * (g.ins + .1f), .07f, 4, wood * .8f);
            for (int j = 0; j < k; j++) { const vec3 c = h - Y * R + F * lerpf(-l * .9f, l * .9f, j / (k - 1.0f)); m.tube(c - S * .06f, c + S * .06f, R * .92f, R * .92f, fine ? 10 : 5, V(.16f, .16f, .18f)); }
            continue;
        }
        if (!g.arms) {
            bar(m, h, h - S * .15f, .03f * thin, 3, metal);
            continue;
        }
        vec3 a = g.hang ? h + Y * g.ins : h - Y * (g.ins + .1f);
        if (!g.hang) {
            m.tube(a, h, .03f, clampf(g.ins * .35f, .035f, .09f), fine ? 6 : 3, glass);
            continue;
        }
        bar(m, a, h, .035f * thin, 3, metal * .7f);
        int discs = tmax(2, tmin(fine ? 7 : 2, (int)(g.ins / .22f)));
        for (int k = 0; k < discs; k++) {
            vec3 c = mix(a, h, (k + .7f) / (discs + .4f));
            float R = clampf(g.ins * .085f, .07f, .2f);
            m.tube(c + Y * (fine ? .05f : g.ins * .18f), c - Y * (fine ? .05f : g.ins * .18f), R * .45f, R, fine ? 7 : 4, glass);
        }
    }
    if (g.kind < 2 && spot(p.id, 4, 70, q.seed) < v[LN_CAN]) { // a transformer and what goes into it
        float y = H * .70f, R = clampf(H * .03f, .16f, .34f);
        vec3 a = at(W + R + .06f, y - R * 1.5f), b = at(W + R + .06f, y + R * 1.5f);
        m.tube(a, b, R, R, fine ? 10 : 6, V(.55f, .58f, .57f));
        bar(m, at(0, y), at(W + R, y), .05f, 3, metal * .7f);
        for (int k = 0; k < 2; k++) bar(m, b + F * (k ? .1f : -.1f), g.hook(p, up, k % g.n, false) - org, .014f * thin, 3, q.c[2]);
    }
}
// The wires from one pole to the next, or the part of them between t0 and t1.
static void strings(const Made& q, Mold& m, bool fine, const Post& A, const Post& B, vec3 org, float up, float t0 = 0, float t1 = 1) {
    Rig g(q);
    const float* v = q.v;
    vec3 way = B.p - A.p, Y = V(0, up, 0);
    float span = sqrtf(way.x * way.x + way.z * way.z);
    if (span < .5f) return;
    const bool fa = A.dx * way.x + A.dz * way.z < 0, fb = B.dx * way.x + B.dz * way.z < 0;
    const int all = g.count(), w = tmax(1, g.arms) * g.n, n = fine ? tmax(6, tmin(16, (int)(span / 6))) : 5;
    const u32 id = A.id * 31 + B.id;
    vec3 f = V(way.x, 0, way.z) * (1 / span);
    for (int i = 0; i < all; i++) {
        vec3 a = g.hook(A, up, i, fa) - org, b = g.hook(B, up, i, fb) - org;
        bool top = i == w && v[LN_TOP] > .5f, cable = i > w || (i == w && !top);
        float sag = v[LN_SAG] * span * (top ? .7f : cable ? 1.15f : 1 + .1f * (spot(id, i, 71, q.seed) - .5f)), r = v[LN_THICK] * .005f * (cable ? 1.7f : top ? .8f : 1);
        auto at = [&](float t) { return mix(a, b, t) - Y * (sag * 4 * t * (1 - t)); };
        if (spot(id, i, 72, q.seed) < v[LN_WORN] * .35f) { // torn: it hangs from the first pole
            if (t0 > 0) continue;
            float fall = tmin(g.H * .55f, span * .4f);
            vec3 last = a;
            for (int k = 1; k <= 5; k++) {
                float u = k / 5.0f;
                vec3 c = a + f * (fall * .35f * sqrtf(u)) - Y * (fall * u * u);
                bar(m, last, c, r, 3, q.c[2]);
                last = c;
            }
            continue;
        }
        int k0 = (int)floorf(t0 * n + .001f), k1 = (int)ceilf(t1 * n - .001f);
        for (int k = k0; k < k1; k++) {
            float u0 = tmax(t0, k / (float)n), u1 = tmin(t1, (k + 1) / (float)n);
            if (u1 > u0) bar(m, at(u0), at(u1), r, 3, q.c[2]);
        }
        if (g.kind > 4 && i < w) { // up on the one side, down on the other
            const bool cabin = g.kind == 6;
            const int many = tmax(1, (int)(span / (cabin ? 26 : 12)));
            const vec3 S = V(-f.z, 0, f.x), F = f * (i & 1 ? -1.0f : 1.0f), metal = V(.52f, .55f, .58f), paint = q.c[1];
            for (int k = 0; k < many; k++) {
                const float t = (k + .5f) / many;
                if (t < t0 || t >= t1) continue;
                const vec3 h = at(t), a = h - F * .22f - Y * .5f;
                const int nb = fine ? 6 : 3;
                bar(m, h, a, .045f, nb, metal);
                if (!cabin) { // a bench with a bar in front
                    const vec3 b = h - F * .24f - Y * 2.2f, s0 = h - Y * 2.95f + F * .05f;
                    bar(m, a, b, .045f, nb, metal);
                    brick(m, s0, S, Y * .05f, F * .24f, paint), brick(m, s0 - F * .25f + Y * .34f, S, Y * .25f, F * .035f, paint);
                    for (int e = -1; e <= 1; e += 2) {
                        const vec3 c = S * (1.02f * e);
                        bar(m, b, b + c, .035f, nb, metal), bar(m, b + c, s0 - F * .22f + c, .035f, nb, metal), bar(m, s0 - F * .22f + c, s0 + F * .24f + c, .03f, nb, metal);
                        if (fine) bar(m, b + c - Y * .28f, b + c - Y * .30f + F * .62f, .02f, 5, metal), bar(m, s0 + S * (.5f * e) + F * .42f + Y * .36f, s0 + S * (.5f * e) + F * .50f - Y * .42f, .018f, 5, metal), bar(m, s0 + S * (.5f * e - .22f) + F * .50f - Y * .42f, s0 + S * (.5f * e + .22f) + F * .50f - Y * .42f, .02f, 5, metal);
                    }
                    if (fine) bar(m, b - S * 1.02f - Y * .30f + F * .62f, b + S * 1.02f - Y * .30f + F * .62f, .022f, 5, metal);
                    continue;
                }
                const vec3 c = h - F * .22f - Y * 2.45f; // room for eight
                bar(m, h, a, .08f, nb, metal * .45f), bar(m, a, c + Y * .97f, .08f, nb, metal * .45f), brick(m, h, S * .09f, Y * .12f, F * .34f, metal * .45f);
                brick(m, c - Y * .62f, S * .92f, Y * .42f, F * .98f, paint), brick(m, c + Y * .26f, S * .86f, Y * .48f, F * .92f, V(.14f, .20f, .25f)), brick(m, c + Y * .86f, S * .96f, Y * .12f, F * 1.02f, paint * 1.05f);
                for (int e = 0; e < 4; e++) brick(m, c + S * (e & 1 ? .87f : -.87f) + F * (e & 2 ? .93f : -.93f) + Y * .26f, S * .05f, Y * .50f, F * .05f, paint);
                if (fine) brick(m, c - Y * 1.10f, S * .60f, Y * .06f, F * .80f, metal * .6f), brick(m, c + S * .96f - Y * .42f, S * .04f, Y * .26f, F * .34f, metal);
            }
        }
        if (v[LN_BALLS] > .02f && i == (v[LN_TOP] > .5f ? w : 0)) {
            int nb = tmax(1, tmin(12, (int)(v[LN_BALLS] * span / 12)));
            for (int k = 0; k < nb; k++) {
                float t = (k + .5f) / nb;
                if (t >= t0 && t < t1) m.ball(at(t), V(.38f, .38f, .38f), fine ? 8 : 5, fine ? 6 : 3, k & 1 ? V(.93f, .92f, .88f) : V(.86f, .24f, .12f), 0, 1, .15f);
            }
        }
    }
    if (!fine) return;
    int birds = (int)(v[LN_BIRDS] * 14 * spot(id, 5, 73, q.seed) + .3f);
    float mid = .15f + .7f * spot(id, 6, 73, q.seed);
    int on = spot(id, 7, 73, q.seed) < .6f ? 0 : (int)(spot(id, 8, 73, q.seed) * w * .999f);
    if (spot(id, on, 72, q.seed) < v[LN_WORN] * .35f) return;
    vec3 a = g.hook(A, up, on, fa) - org, b = g.hook(B, up, on, fb) - org;
    float sag = v[LN_SAG] * span * (1 + .1f * (spot(id, on, 71, q.seed) - .5f));
    for (int k = 0; k < birds; k++) { // they sit close together, but not too close
        float t = mid + (k - birds * .5f + .5f * spot(id, k, 74, q.seed)) * .38f / span, h = spot(id, k, 75, q.seed) < .5f ? 1.0f : -1.0f;
        if (t < tmax(t0, .02f) || t >= tmin(t1, .98f)) continue;
        vec3 c = mix(a, b, t) - Y * (sag * 4 * t * (1 - t) - .085f), s = V(-f.z, 0, f.x) * h, ink = V(.13f, .13f, .16f) * (1 + spot(id, k, 76, q.seed));
        m.tube(c - s * .13f - Y * .05f, c + s * .02f, .012f, .055f, 5, ink);
        m.tube(c + s * .02f, c + s * .08f + Y * .05f, .055f, .035f, 5, ink);
        m.ball(c + s * .09f + Y * .075f, V(.04f, .04f, .04f), 5, 3, ink, 0, 1);
    }
}
static void line(const Made& q, Mold& m, bool fine) { // a few poles in a row, on level ground
    int n = (int)(q.v[LN_POLES] + .5f);
    std::vector<Post> p;
    vec3 at = V(0, 0, 0), lo = at, hi = at;
    float a = 0, turn = q.v[LN_BEND] * .55f;
    for (int i = 0; i < n; i++) {
        float d = i && i < n - 1 ? a - turn * .5f : a;
        Post k = { at, cosf(d), sinf(d), (u32)i + 1, true, true };
        p.push_back(k);
        lo = V(tmin(lo.x, at.x), 0, tmin(lo.z, at.z));
        hi = V(tmax(hi.x, at.x), 0, tmax(hi.z, at.z));
        at += V(cosf(a), 0, sinf(a)) * q.v[LN_EVERY];
        if (i + 2 < n) a += turn;
    }
    for (Post& k : p) k.p = k.p - (lo + hi) * .5f;
    for (int i = 0; i < n; i++) {
        pole(q, m, fine, p[i], V(0, 0, 0), 1);
        if (i + 1 < n) strings(q, m, fine, p[i], p[i + 1], V(0, 0, 0), 1);
    }
}
static void roadside(const Flow& f, Mold& m, bool fine) { // the poles beside a sample of road
    Made q = roadPoles();
    q.v[LN_EVERY] = f.q.v[RD_EVERY];
    std::vector<Post> p;
    int n = tmax(1, (int)(f.len / f.q.v[RD_EVERY]));
    for (int i = 0; i <= n && i < 12; i++) {
        float s = tmin(f.len, i * f.q.v[RD_EVERY]);
        auto k = f.at(s);
        float off = f.all + 1.2f;
        Post o = { V(k.x - k.dz * off, 0, k.z + k.dx * off), k.dx, k.dz, (u32)i + 1, true, true };
        p.push_back(o);
    }
    for (size_t i = 0; i < p.size(); i++) {
        pole(q, m, fine, p[i], V(0, 0, 0), 1);
        if (i + 1 < p.size()) strings(q, m, fine, p[i], p[i + 1], V(0, 0, 0), 1);
    }
}
