// growdeep.h - what is found in caves: dripstone, crystals, and what miners and animals left there. growreef.h and growsea.h go on under
// water. Included by grow.h, inside its namespace, after growwave.h, whose tools it uses. Like there everything is made looking toward
// -z, and putDown turns it round at the end, so that a finished fish swims toward +z. shaders/mesh.vert moves whatever is alive.
#pragma once

enum { K_SPELEO = 25, K_CAVEGEAR = 26, K_CORAL = 27, K_SEAPLANT = 28, K_SEALIFE = 29, K_WRECK = 30 }; // their places among the kinds
static const vec3 BODY = { 0, 0, 0 };                                                                 // for net: it looks away from its own middle

// ---- tools
// A soft skin over a grid of points: P(u, v), both from 0 to 1. round: u goes all the way round. out: which way it looks, or BODY
static void net(Mold& m, int nu, int nv, bool round, vec3 out, const Skin& P, const Dye& C) {
    const int w = nu + 1;
    const bool body = round && len(out) < .01f;
    std::vector<vec3> p((size_t)w * (nv + 1)), n(p.size()), c(p.size()), mid(nv + 1, V(0, 0, 0));
    for (int j = 0; j <= nv; j++) {
        for (int i = 0; i <= nu; i++) p[j * w + i] = round && i == nu ? p[j * w] : P(i / (float)nu, j / (float)nv);
        for (int i = 0; i < nu; i++) mid[j] += p[j * w + i] * (1.0f / nu);
    }
    float sum = 0;
    std::vector<char> pole(p.size(), 0);
    for (int j = 0; j <= nv; j++)
        for (int i = 0; i <= nu; i++) {
            const vec3 a = p[j * w + (i ? i - 1 : round ? nu - 1 : 0)], b = p[j * w + (i < nu ? i + 1 : round ? 1 : nu)], d = p[tmax(0, j - 1) * w + i], e = p[tmin(nv, j + 1) * w + i];
            const vec3 q = cross(b - a, e - d);
            const float l = len(q);
            if (l < 1e-10f || (round && len(p[j * w + i] - mid[j]) < 1e-5f)) { // the tip of something: it looks away from the rest
                pole[j * w + i] = 1;
                n[j * w + i] = body ? mid[j] - mid[j < nv ? j + 1 : j - 1] : out;
                continue;
            }
            n[j * w + i] = q * (1 / l);
            sum += dot(q, body ? p[j * w + i] - mid[j] : out);
        }
    for (size_t i = 0; i < p.size(); i++) {
        if (sum < 0 && !pole[i]) n[i] = -n[i];
        n[i] = norm(n[i] + V(0, 1e-7f, 0));
        c[i] = C((i % w) / (float)nu, (i / w) / (float)nv, p[i], n[i]);
    }
    for (int j = 0; j < nv; j++)
        for (int i = 0; i < nu; i++) {
            const int q[4] = { j * w + i, j * w + i + 1, (j + 1) * w + i + 1, (j + 1) * w + i };
            for (int t = 0; t < 2; t++) {
                const int x[3] = { q[0], q[1 + t], q[2 + t] };
                const vec3 a[3] = { p[x[0]], p[x[1]], p[x[2]] }, b[3] = { n[x[0]], n[x[1]], n[x[2]] }, k[3] = { c[x[0]], c[x[1]], c[x[2]] };
                if (len(cross(a[1] - a[0], a[2] - a[0])) > 1e-11f) soft(m, a, b, k);
            }
        }
}
static vec3 onLine(const std::vector<vec3>& p, float t) { // a soft line through these points
    const int n = (int)p.size();
    const float f = clampf(t, 0, 1) * (n - 1);
    const int i = tmax(0, tmin(n - 2, (int)f));
    const float s = f - i;
    const vec3 a = p[tmax(0, i - 1)], b = p[i], c = p[i + 1], d = p[tmin(n - 1, i + 2)];
    return (b * 2 + (c - a) * s + (a * 2 - b * 5 + c * 4 - d) * (s * s) + (b * 3 - a - c * 3 + d) * (s * s * s)) * .5f;
}
static float onLine(const std::vector<float>& p, float t) {
    if (p.size() < 2) return p[0];
    const float f = clampf(t, 0, 1) * (p.size() - 1);
    const int i = tmin((int)p.size() - 2, (int)f);
    return lerpf(p[i], p[i + 1], f - i);
}
// Something round along a line, as thick as r says from end to end. C(t, angle, p, n)
static void worm(Mold& m, const std::vector<vec3>& line, const std::vector<float>& r, int n, int rows, const Dye& C, float flat = 1) {
    std::vector<vec3> c(rows + 1), x(rows + 1), y(rows + 1);
    for (int j = 0; j <= rows; j++) c[j] = onLine(line, j / (float)rows);
    for (int j = 0; j <= rows; j++) {
        const vec3 d = norm(c[tmin(rows, j + 1)] - c[tmax(0, j - 1)] + V(0, 1e-7f, 0)), side = cross(d, fabsf(d.y) < .9f ? UP : V(0, 0, 1));
        const vec3 k = j ? x[j - 1] - d * dot(x[j - 1], d) : side;
        x[j] = norm(len(k) > 1e-4f ? k : side);
        y[j] = cross(d, x[j]);
    }
    net(
        m, n, rows, true, BODY,
        [&](float u, float v) {
            const int j = (int)(v * rows + .5f);
            const float a = 2 * PI * u, q = tmax(0.0f, onLine(r, v));
            return c[j] + x[j] * (cosf(a) * q) + y[j] * (sinf(a) * q * flat);
        },
        [&](float u, float v, vec3 p, vec3 nn) { return C(v, 2 * PI * u, p, nn); });
}
static void worm(Mold& m, const std::vector<vec3>& line, const std::vector<float>& r, int n, int rows, vec3 col) {
    worm(m, line, r, n, rows, [&](float, float, vec3, vec3) { return col; });
}
static void shard(Mold& m, vec3 p, vec3 d, float L, float R, vec3 a, vec3 b, float turn) { // a crystal with six sides and a point
    const vec3 x0 = norm(cross(d, fabsf(d.y) < .9f ? UP : V(1, 0, 0))), y0 = cross(d, x0), x = x0 * cosf(turn) + y0 * sinf(turn), y = cross(d, x);
    const vec3 tip = p + d * L + x * (R * .25f);
    for (int i = 0; i < 6; i++) {
        const float s = PI / 3, back = tmin(.6f, .9f * R / L);
        const vec3 e = x * cosf(i * s) + y * sinf(i * s), f = x * cosf((i + 1) * s) + y * sinf((i + 1) * s), out = norm(e + f);
        const float g = .86f + .14f * cosf(i * 2.1f + turn), hi = 1 - back * (1 + .4f * sinf(i * 1.7f + turn)), hj = 1 - back * (1 + .4f * sinf((i + 1) % 6 * 1.7f + turn)), low = tmin(hi, hj) * .5f;
        const vec3 q0 = p + e * R, q1 = p + f * R, q2 = p + d * (L * hj) + f * (R * .92f), q3 = p + d * (L * hi) + e * (R * .92f), h0 = p + d * (L * low) + e * (R * .97f), h1 = p + d * (L * low) + f * (R * .97f);
        m.quad(q0, q1, h1, h0, mix(a, b, .15f) * g, out);
        m.quad(h0, h1, q2, q3, mix(a, b, .55f) * g, out);
        m.tri(q3, q2, tip, b * (g * 1.05f), norm(out + d * .6f));
    }
}
static void upsideDown(Mold& m) { // what was built from the ground up hangs down
    float top = 0;
    for (const Vtx& t : m.v) top = tmax(top, t.p[1]);
    for (Vtx& t : m.v) t.p[1] = top - t.p[1], t.n[1] = (int8_t)-t.n[1];
}
static void spread(Mold& m, const Mold& one, vec3 at, float yaw, float k) { // one more of the same, somewhere else
    const float c = cosf(yaw), s = sinf(yaw);
    for (Vtx t : one.v) {
        const vec3 p = V(t.p[0] * c + t.p[2] * s, t.p[1], t.p[2] * c - t.p[0] * s) * k + at;
        const float x = t.n[0] * c + t.n[2] * s, z = t.n[2] * c - t.n[0] * s;
        t.p[0] = p.x, t.p[1] = p.y, t.p[2] = p.z;
        t.n[0] = (int8_t)clampf(x, -127, 127), t.n[2] = (int8_t)clampf(z, -127, 127);
        m.v.push_back(t);
    }
}
static float bumpy(vec3 p, float often, u32 seed) { return noise(p * often + V(40, 40, 40), seed) * .65f + noise(p * (often * 2.3f) + V(80, 80, 80), seed + 1) * .35f - .5f; } // -.5 to .5
static float patch(vec3 p, float often, u32 seed, float hard = 1.4f) { return clampf(.5f + hard * bumpy(p, often, seed), 0, 1); }                                                // 0 to 1

// ---- dripstone and crystals
static const char* const SPELEOS[] = { "stalactites", "stalagmites", "column", "curtain", "flowstone", "terraces", "geode", "giant crystals", "glow worms", "roots", "cobweb", "arch" };
enum { SP_TITES, SP_MITES, SP_COLUMN, SP_CURTAIN, SP_FLOW, SP_TERRACE, SP_GEODE, SP_CRYSTAL, SP_WORMS, SP_ROOTS, SP_WEB, SP_ARCH };
enum { SO_WHAT, SO_SIZE, SO_MANY, SO_THICK, SO_SPREAD, SO_ROUGH, SO_GLOW };
static const Knob SPELEO[] = {
    { "what", 0, 11, 1, 0, SPELEOS },
    { "size, m", .1f, 40, .05f, 0, 0 },
    { "how many", 1, 40, 1, 0, 0 },
    { "thick", .2f, 3, .01f, 0, 0 },
    { "spread out", .1f, 3, .01f, 0, 0 },
    { "rough", 0, 1, .01f, "looks", 0 },
    { "glows", 0, 1, 1, 0, NOYES },
};
static void dripCone(Mold& m, vec3 foot, float L, float R, int n, int rows, float rough, u32 seed, vec3 a, vec3 b, vec3 lean) {
    const float slim = L / tmax(R, 1e-3f), one = 1 / tmax(R, 1e-3f);
    net(
        m, n, rows, true, BODY,
        [&](float u, float t) {
            const vec3 d = round_(2 * PI * u);
            const float ring = .10f * sinf(t * slim * 1.7f + seed) + .06f * sinf(t * slim * 4.1f), flare = 1 + 1.1f * expf(-t * 9);
            const float k = R * powf(tmax(0.0f, 1 - t), .72f) * flare * tmax(.2f, 1 + rough * (ring + 1.1f * bumpy(V(d.x, t * slim * .35f, d.z), 1.3f, seed)));
            return foot + d * k + UP * (L * t) + lean * (t * t * L);
        },
        [&](float, float t, vec3 p, vec3 nn) { return mix(a, b, patch(V(p.x, p.y * 3, p.z) * one, .55f, seed + 9)) * (.80f + .20f * t + .10f * nn.y); });
}
static void plate(Mold& m, float R, float h, int n, u32 seed, vec3 a, vec3 b) { // what they all grow out of
    net(
        m, n, 4, true, UP,
        [&](float u, float v) {
            const vec3 d = round_(2 * PI * u);
            const float r = R * (1 + .55f * bumpy(d, 1.2f, seed + 5));
            return d * (r * (1 - v)) + UP * (h * (1 - (1 - v) * (1 - v)) * (.8f + .5f * bumpy(d * (1 - v), 2, seed + 6)));
        },
        [&](float, float, vec3 p, vec3) { return mix(a, b, patch(p * (1 / R), 2.5f, seed + 7, 1)) * .85f; });
}
static void flatFoot(Mold& m) { // cut off level where the rock begins it grows out of
    for (Vtx& t : m.v) t.p[1] = tmax(t.p[1], 0.0f);
}
static void speleo(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SO_WHAT], many = (int)v[SO_MANY];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2];
    const float rough = v[SO_ROUGH], T = v[SO_THICK], S = v[SO_SPREAD];
    const bool lit = v[SO_GLOW] > .5f;
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 90);
    if (what == SP_TITES || what == SP_MITES) {
        const float R = .16f * T, wide = many > 1 ? .42f * S : 0;
        const int budget = fine ? 9000 : 1300, rows = tmax(3, tmin(fine ? 26 : 7, (int)sqrtf(budget / 2.0f / many * 1.6f))), n = tmax(4, tmin(fine ? 20 : 7, budget / 2 / many / rows));
        for (int i = 0; i < many; i++) {
            const float e = sqrtf(i / (float)many), a = i * GOLD + sd, L = i ? tmax(.12f, (1 - .55f * e) * r(.35f, 1)) : 1, x = i ? e * wide * r(.8f, 1.2f) : 0;
            const float rr = R * (i ? r(.45f, .85f) * (.4f + .6f * L) : 1);
            const vec3 lean = V(r(-.03f, .03f), 0, r(-.03f, .03f));
            dripCone(m, V(cosf(a) * x, 0, sinf(a) * x), L, rr, n, rows, rough, sd + i * 7, A, B, lean);
            if (what == SP_TITES && many < 14 && fine) { // a drop at its end
                m.glow = lit;
                orb(m, V(cosf(a) * x, L * .998f, sinf(a) * x) + lean * L, tmin(.010f, rr * .3f), 6, 4, [&](vec3) { return mix(C, V(1, 1, 1), .4f); });
                m.glow = false;
            }
        }
        if (what == SP_TITES) upsideDown(m);
    } else if (what == SP_COLUMN) {
        const float R = .13f * T;
        net(
            m, fine ? 44 : 14, fine ? 60 : 14, true, BODY,
            [&](float u, float t) {
                const vec3 d = round_(2 * PI * u);
                const float e = 2 * t - 1, flute = .10f * sinf(u * 2 * PI * 9 + 3 * bumpy(d, 1, sd) + t * 2), rings = .07f * sinf(t * 34 + 3 * d.x) + .05f * sinf(t * 71 + 2 * d.z);
                return d * (R * (.62f + 1.15f * powf(fabsf(e), 3.2f) + rough * (flute + rings + .9f * bumpy(V(d.x * .8f, t * 6, d.z * .8f), 1.2f, sd + 2)))) + UP * t;
            },
            [&](float u, float t, vec3 p, vec3) { return mix(A, B, patch(V(p.x * 9, p.y * 5, p.z * 9), .8f, sd + 3)) * (.86f + .14f * sinf(u * 2 * PI * 9 + t * 2)); });
        for (int i = 0; i < tmin(many, 14) - 1; i++) { // smaller ones that stand and hang around it
            const float a = i * GOLD, x = R * r(1.6f, 2.6f) * S, L = r(.12f, .34f);
            Mold one;
            one.keep = m.keep;
            dripCone(one, V(0, 0, 0), L, R * r(.18f, .32f), fine ? 9 : 4, fine ? 9 : 3, rough, sd + 50 + i, A, B, V(0, 0, 0));
            if (i & 1) upsideDown(one);
            spread(m, one, V(cosf(a) * x, i & 1 ? 1 - L : 0, sinf(a) * x), 0, 1);
        }
    } else if (what == SP_CURTAIN) {
        const int folds = tmax(1, tmin(many, 9));
        for (int k = 0; k < folds; k++) {
            const float z0 = (k - (folds - 1) * .5f) * .16f * S, wide = .55f * r(.75f, 1.1f), deep = r(.62f, 1), ph = r(0, 6), off = r(-.12f, .12f);
            for (int two = 0; two < 2; two++)
                net(
                    m, fine ? tmin(48, 430 / folds) : 10, fine ? 14 : 4, false, V(0, 0, two ? 1.0f : -1.0f),
                    [&](float x, float y) {
                        const float amp = .05f * T * (.4f + .9f * y), z = z0 + amp * (sinf(x * 9 + ph) + .5f * sinf(x * 21 + ph * 2)), L = deep * (.45f + .55f * sinf(PI * clampf(x * .92f + .06f, 0, 1))) * (1 + .22f * sinf(x * 17 + ph));
                        return V((x - .5f) * 2 * wide + off, 1 - L * y * .82f, z + (two ? 1 : -1) * (.010f + .010f * T * y));
                    },
                    [&](float x, float y, vec3, vec3) { // the bands that give it the name bacon
                        const float s = noise(V(x * 3, y * 13 + 1.2f * sinf(x * 7), k * 3.0f), sd);
                        return mix(A, s > .55f ? B : mix(A, B, .3f), .85f) * (.80f + .22f * y);
                    });
        }
        Mold top;
        top.keep = m.keep;
        plate(top, .56f, .06f, fine ? 24 : 9, sd + 3, A, B);
        upsideDown(top);
        for (Vtx t : top.v) {
            t.p[1] += .955f, t.p[2] *= .20f + .15f * folds * S;
            m.v.push_back(t);
        }
    } else if (what == SP_FLOW) {
        const int steps = tmax(2, tmin(many, 9));
        net(
            m, fine ? 72 : 18, fine ? 46 : 12, true, UP,
            [&](float u, float t) {
                const vec3 d = round_(2 * PI * u);
                const float s = (1 - t) * steps, whole = floorf(s), in = s - whole, lip = smooth(0, .32f, in), h = tmax(0.0f, (steps - whole - lip) / steps);
                const float drip = .10f * powf(fabsf(sinf(u * PI * (14 + (int)s * 4) + whole)), .6f) * (in > .05f && in < .9f ? 1 : .3f);
                const float x = (1 - t) * (.52f * S + .15f) * (1 + rough * .9f * bumpy(d, 1.3f, sd)) - (t < 1 ? drip * .10f : 0);
                return d * tmax(0.0f, x) + UP * (h * .62f * T * (1 + .3f * bumpy(d * (1 - t), 2, sd + 4)));
            },
            [&](float u, float, vec3 p, vec3 nn) { return mix(A, B, clampf(patch(V(p.x * 3, p.y * 9, p.z * 3), 1, sd + 5) + .15f * sinf(u * PI * 28), 0, 1)) * (.72f + .28f * clampf(nn.y + .4f, 0, 1)); });
    } else if (what == SP_TERRACE) { // pools one below the other, each held by its own rim
        const int pools = tmax(2, tmin(many, 14)), n = fine ? 34 : 12;
        for (int i = 0; i < pools; i++) {
            const float t = i / (float)pools, a = i * .9f + r(-.3f, .3f), R = r(.13f, .22f) * (1.25f - .3f * t) * sqrtf(5.0f / pools) * T, x = sinf(a) * .22f * S, z = .46f - t * .92f, y = .035f + .19f * (1 - t);
            const vec3 c = V(x, 0, z);
            const u32 own = sd + i * 13;
            auto rim = [&](float u) { return R * (1 + .30f * bumpy(round_(2 * PI * u), 1.5f, own) + .05f * sinf(u * 2 * PI * 7)); };
            net(
                m, n, 7, true, UP,
                [&](float u, float w) { // from the foot of the wall over the rim and down to the water
                    static const float X[8] = { 1.22f, 1.12f, 1.06f, 1.03f, 1.0f, .96f, .93f, .92f }, Y[8] = { 0, -.05f, -.02f, .004f, .012f, .006f, -.012f, -.03f };
                    const int k = (int)(w * 7 + .5f);
                    return c + round_(2 * PI * u) * (rim(u) * X[k]) + UP * (k ? tmax(0.0f, y + Y[k] + (k < 7 ? .010f * sinf(u * 2 * PI * 11) * rough : 0)) : 0);
                },
                [&](float, float w, vec3 p, vec3) { return mix(A, B, patch(p * 8, 1, own)) * (.8f + .25f * w); });
            m.glow = lit;
            const vec3 mid = c + UP * (y - .012f);
            for (int k = 0; k < n; k++) m.tri(mid, mid + round_(2 * PI * k / n) * (rim(k / (float)n) * .945f), mid + round_(2 * PI * (k + 1) / n) * (rim((k + 1) % n / (float)n) * .945f), C * (.94f + .06f * sinf(k * 1.3f)), UP);
            m.glow = false;
        }
    } else if (what == SP_GEODE) {
        const vec3 ax = norm(V(.12f, .55f, -.82f)), x = norm(cross(ax, UP)), y = cross(ax, x);
        auto at = [&](float u, float t, float R) { // t: 0 at the opening, 1 at its bottom
            const float a = 2 * PI * u, b = PI - 1.95f * (1 - t);
            const vec3 d = x * (cosf(a) * sinf(b)) + y * (sinf(a) * sinf(b)) + ax * cosf(b);
            return d * (R * (1 + (.30f * rough + .06f) * bumpy(d, 1.7f, sd)));
        };
        const int n = fine ? 44 : 14, k = fine ? 20 : 7;
        net(m, n, k, true, BODY, [&](float u, float t) { return at(u, t, .5f); }, [&](float, float, vec3 p, vec3) { return mix(A, A * .6f, patch(p, 6, sd + 3)); });
        net(m, n, k, true, ax, [&](float u, float t) { return at(u, t, .40f); }, [&](float, float t, vec3, vec3) { return t < .12f ? V(.9f, .9f, .92f) : B * .55f; });
        net(m, n, 3, true, ax, [&](float u, float t) { return at(u, 0, lerpf(.40f, .5f, t)); }, [&](float, float t, vec3, vec3) { return t < .5f ? V(.93f, .92f, .94f) : mix(A, C, .5f); });
        const int cry = fine ? 90 + many * 8 : 34;
        for (int i = 0; i < cry; i++) {
            const float u = i * .618034f, t = clampf(sqrtf((i + .5f) / cry) - .02f, .10f, 1);
            const vec3 p = at(u - floorf(u), 1.1f - t, .41f), d = norm(-p + r.dir() * .13f);
            m.glow = lit && i % 3 == 0;
            shard(m, p, d, .16f * T * r(.45f, 1), .026f * T * r(.6f, 1.2f), B * r(.7f, 1), mix(C, V(1, 1, 1), r(0, .35f)), r(0, 3));
        }
        m.glow = false;
    } else if (what == SP_CRYSTAL) {
        for (int i = 0; i < many; i++) {
            const float a = i * GOLD + sd * .7f, e = sqrtf((i + .3f) / many), L = i ? r(.35f, .95f) * (1 - .35f * e) : 1;
            const vec3 d = norm(round_(a) * (.25f + 1.1f * e * r(.5f, 1.2f)) + UP * r(.55f, 1));
            m.glow = lit && i % 4 == 1;
            shard(m, round_(a) * (e * .30f * S) - d * .04f, d, L, .062f * T * r(.55f, 1.1f) * (.6f + .4f * L), mix(A, B, r(0, .5f)), mix(B, V(1, 1, 1), r(0, .4f)), r(0, 3));
        }
        m.glow = false;
        for (int i = 0; i < (fine ? 26 : 8); i++) { // stubs around the big ones, where a plate would only cover up the rock
            const float a = i * GOLD + 1, e = r(.15f, 1.1f);
            shard(m, round_(a) * (e * .32f * S), norm(round_(a) * r(.2f, 1.1f) + UP), r(.05f, .16f), .03f * T * r(.5f, 1.1f), mix(A, C, r(0, .6f)), B, r(0, 3));
        }
        flatFoot(m);
    } else if (what == SP_WORMS) {
        const int n = many * 3, beads = fine ? tmin(9, 260 / n + 2) : 1;
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .5f) / n), a = i * GOLD, L = i ? r(.35f, 1) * (1 - .3f * e) : 1;
            const vec3 p = V(cosf(a) * e * .5f * S, 0, sinf(a) * e * .5f * S);
            m.glow = false;
            hose(m, { p, p + UP * L }, { .0022f * T }, 3, mix(C, V(.6f, .65f, .7f), .5f), false);
            m.glow = lit;
            for (int k = 0; k < beads; k++) {
                const float t = fine ? (k + 1.0f) / beads : 1;
                orb(m, p + UP * (L * t), (.0048f + .003f * t) * T * (fine ? 1 : 1.6f), fine ? 5 : 3, 3, [&](vec3) { return mix(B, A, t); });
            }
            hose(m, { p + V(-.012f, .006f, 0) * T, p + V(.014f, .008f, .004f) * T }, { .006f * T, .003f * T }, fine ? 5 : 3, A, true); // and the worm itself
        }
        m.glow = false;
        upsideDown(m);
    } else if (what == SP_ROOTS) {
        std::function<void(vec3, vec3, float, float, int)> go = [&](vec3 p, vec3 d, float L, float R, int depth) {
            std::vector<vec3> line = { p };
            for (int i = 0; i < 5; i++) {
                d = norm(d + V(r(-.5f, .5f), r(-.05f, .3f), r(-.5f, .5f)) * (.5f + rough));
                if (d.y < .15f) d = norm(V(d.x, .15f, d.z));
                p += d * (L / 5);
                line.push_back(p);
                if (depth && i && r() < .75f) go(p, norm(d + V(r(-1, 1), .2f, r(-1, 1))), L * r(.3f, .6f) * (1 - i * .1f), R * .5f, depth - 1);
            }
            const vec3 c = mix(A, B, r());
            worm(m, line, { R, R * .7f, R * .45f, R * .12f }, fine ? (depth ? 7 : 4) : 3, fine ? (depth ? 12 : 6) : 3, [&](float t, float, vec3 k, vec3) { return c * (.75f + .35f * noise(k * 40.0f + V(50, 50, 50), sd)) * (1 - .15f * t); });
        };
        const int n = tmin(many, 14);
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .3f) / n), a = i * GOLD;
            Rng own(sd + i, 94); // the same few big ones from afar
            const vec3 d = norm(V(own(-.3f, .3f), 1, own(-.3f, .3f)));
            go(V(cosf(a) * e * .3f * S, 0, sinf(a) * e * .3f * S), d, own(.5f, .95f), .022f * T * own(.6f, 1.2f), fine ? (n > 8 ? 1 : 2) : n > 6 ? 0 : 1);
        }
        upsideDown(m);
    } else if (what == SP_WEB) {
        const int arms = tmax(7, tmin(15, many)), turns = fine ? 12 : 4;
        std::vector<float> R(arms), an(arms);
        for (int i = 0; i < arms; i++) R[i] = r(.62f, 1) * .5f, an[i] = 2 * PI * (i + r(-.25f, .25f)) / arms;
        auto P = [&](int i, float t) { return V(cosf(an[i % arms]) * R[i % arms] * t, .5f + sinf(an[i % arms]) * R[i % arms] * t, .06f * S * (1 - t) * (1 - t) - .10f * S * t * t * sinf(an[i % arms] * 2)); };
        const float th = .0011f * T * (fine ? 1 : 1.8f);
        m.glow = lit;
        for (int i = 0; i < arms; i++) {
            hose(m, { P(i, 0), P(i, .5f), P(i, 1) }, { th }, 3, A, false);
            for (int k = 1; k <= turns; k++) {
                const float t0 = (k + i / (float)arms) / (turns + 1.4f), t1 = (k + (i + 1) / (float)arms) / (turns + 1.4f);
                if (spot(i, k, 3, sd) < rough * .4f) continue;
                const vec3 a = P(i, t0), b = P(i + 1, t1), c = mix((a + b) * .5f, V(0, .5f, 0), .10f);
                if (fine) hose(m, { a, c, b }, { th * .8f }, 3, A * .92f, false);
                else hose(m, { a, b }, { th * .8f }, 3, A * .92f, false);
            }
        }
        m.glow = false;
        orb(m, V(.05f, .56f, .02f), .018f * T, fine ? 10 : 5, fine ? 7 : 3, [&](vec3) { return B; }); // its owner
        orb(m, V(.05f, .583f, .02f), .010f * T, fine ? 8 : 4, fine ? 5 : 3, [&](vec3) { return B * .8f; });
        for (int i = 0; i < 8; i++) {
            const float g = i & 1 ? 1.0f : -1.0f, k = i / 2 - 1.5f, h = .575f + k * .012f;
            hose(m, { V(.05f + g * .008f, h, .018f), V(.05f + g * .035f, h + k * .018f + .012f, 0), V(.05f + g * .055f, h + k * .034f, .02f) }, { .0022f * T, .001f * T }, 3, B, false);
        }
    } else {
        const float R = .12f * T;
        net(
            m, fine ? 34 : 12, fine ? 60 : 16, true, BODY,
            [&](float u, float t) {
                const float a = PI * t, b = 2 * PI * u;
                const vec3 mid = V(-cosf(a) * .42f * S, sinf(a) * .72f, .06f * sinf(a * 3 + sd)), o = V(-cosf(a), sinf(a) * .9f, 0);
                const float k = R * (1 + .75f * powf(fabsf(2 * t - 1), 3)) * (1 + rough * 1.5f * bumpy(mid * 3 + V(cosf(b) * .4f, 0, sinf(b) * .4f), 1.6f, sd) + rough * .10f * sinf((mid.y + sinf(b) * .1f) * 60));
                vec3 p = mid + o * (cosf(b) * k) + V(0, 0, 1) * (sinf(b) * k * 1.25f);
                p.y = tmax(p.y, 0.0f);
                return p;
            },
            [&](float, float, vec3 p, vec3 nn) { return mix(A, B, patch(V(p.x * 2, p.y * 11, p.z * 2), 1, sd + 5)) * (.82f + .2f * nn.y); });
        for (int i = 0; i < tmin(many, 24); i++) {
            const float a = PI * r(.25f, .75f), L = r(.05f, .22f);
            Mold one;
            one.keep = m.keep;
            dripCone(one, V(0, 0, 0), L, L * r(.10f, .20f), fine ? 7 : 3, fine ? 6 : 3, rough, sd + i, B, A, V(0, 0, 0));
            upsideDown(one);
            spread(m, one, V(-cosf(a) * .42f * S, sinf(a) * .72f - R * .8f - L, r(-.6f, .6f) * R), 0, 1);
        }
    }
    putDown(m, out, v[SO_SIZE], sd);
}

// ---- what people and animals left in caves
static const char* const LEFT[] = { "mine support", "rails", "minecart", "lantern", "ladder", "bones", "cave painting", "campfire", "vein of ore", "rope bridge", "dynamite", "pickaxe and shovel", "stone idol", "hanging lamp", "skull" };
enum { CG_PROP, CG_RAILS, CG_CART, CG_LANTERN, CG_LADDER, CG_BONES, CG_PAINT, CG_FIRE, CG_ORE, CG_BRIDGE, CG_TNT, CG_TOOLS, CG_IDOL, CG_LAMP, CG_SKULL };
enum { GG_WHAT, GG_SIZE, GG_MANY, GG_WORN, GG_LIT };
static const Knob CAVEGEAR[] = {
    { "what", 0, 14, 1, 0, LEFT },
    { "size, m", .1f, 30, .05f, 0, 0 },
    { "how many", 1, 16, 1, 0, 0 },
    { "worn", 0, 1, .01f, "looks", 0 },
    { "lit", 0, 1, 1, 0, NOYES },
};
static void plank(Mold& m, vec3 a, vec3 b, float w, float h, vec3 col) { // from its middle line
    const vec3 d = norm(b - a), s = norm(cross(d, fabsf(d.y) < .95f ? UP : V(0, 0, 1))), u = cross(s, d);
    brick(m, (a + b) * .5f, s * (w * .5f), u * (h * .5f), (b - a) * .5f, col);
}
static void flames(Mold& m, vec3 p, float h, int n, bool fine, vec3 a, vec3 b, Rng& r) {
    m.glow = true;
    for (int i = 0; i < n; i++) {
        const float e = i ? r(.2f, .5f) : 0, H = h * (i ? r(.45f, .85f) : 1);
        const vec3 q = p + round_(i * GOLD) * (e * h * .5f);
        worm(m, { q, q + V(r(-.1f, .1f), .4f, r(-.1f, .1f)) * H, q + V(r(-.2f, .2f), 1, r(-.2f, .2f)) * H }, { h * .10f, h * .17f, h * .10f, 0 }, fine ? 7 : 4, fine ? 8 : 3, [&](float k, float, vec3, vec3) { return mix(a, b, k); });
    }
    m.glow = false;
}
static void boneAt(Mold& m, vec3 a, vec3 b, float r, vec3 col, bool fine) {
    const vec3 d = norm(b - a), s = norm(cross(d, fabsf(d.y) < .9f ? UP : V(1, 0, 0)));
    hose(m, { a, mix(a, b, .2f), mix(a, b, .8f), b }, { r * 1.3f, r * .8f, r * .8f, r * 1.3f }, fine ? 7 : 4, col);
    for (int i = 0; i < (fine ? 4 : 0); i++) orb(m, (i & 1 ? b : a) + s * ((i & 2 ? 1 : -1) * r * .8f), r * 1.25f, 7, 5, [&](vec3) { return col; });
}
static void skullAt(Mold& m, float worn, vec3 col, int want, u32 seed) { // 1 high, looks toward -z
    const vec3 K = V(.05f, .04f, .04f);
    auto f = [&](vec3 p, float) {
        p.x = fabsf(p.x);
        float d = melt(egg(p, V(0, .68f, .07f), V(.30f, .29f, .40f)), egg(p, V(0, .42f, -.13f), V(.21f, .22f, .22f)), .12f); // brain, face
        d = melt(d, pill(p, V(0, .295f, -.225f), V(.08f, .295f, -.18f), .080f, .070f), .05f);                                  // what the upper teeth sit in
        d = melt(d, pill(p, V(.05f, .605f, -.33f), V(.20f, .60f, -.24f), .035f, .030f), .05f);                                 // brows
        d = melt(d, pill(p, V(.20f, .44f, -.22f), V(.30f, .44f, .02f), .045f, .035f), .06f);                                   // cheekbones
        d = melt(d, pill(p, V(0, .10f, -.27f), V(.17f, .13f, -.10f), .065f, .055f), .05f);                                     // jaw
        d = melt(d, pill(p, V(.17f, .13f, -.10f), V(.21f, .36f, .06f), .055f, .045f), .05f);
        d = carve(d, egg(p, V(.125f, .50f, -.33f), V(.088f, .082f, .14f)), .03f);
        d = carve(d, egg(p, V(.028f, .365f, -.36f), V(.034f, .065f, .10f)), .02f);
        return carve(d, egg(p, V(.31f, .52f, -.10f), V(.035f, .09f, .10f)), .05f);
    };
    clayOf(m, V(-.42f, -.02f, -.50f), V(.42f, 1.05f, .56f), want, .05f, .05f, .02f, f, [&](vec3 p, vec3, float open) {
        const float ex = (fabsf(p.x) - .125f) / .095f, ey = (p.y - .50f) / .090f, nx = p.x / .060f, ny = (p.y - .365f) / .070f;
        const float hollow = tmax(smooth(1.1f, .8f, ex * ex + ey * ey) * smooth(-.31f, -.26f, p.z), smooth(1.1f, .7f, nx * nx + ny * ny) * smooth(-.345f, -.31f, p.z)) * (p.z < .0f ? 1 : 0);
        return mix(mix(K, col, smooth(.05f, .75f, open)) * (1 - worn * .5f * patch(p, 5, seed)), K, hollow);
    });
    const int n = want > 2000 ? 6 : 3;
    for (int i = 0; i < n * 2; i++) { // teeth
        if (spot(i, 3, 3, seed) < worn * .5f) continue;
        const float a = (i % n + .5f) / n * 1.7f - .85f;
        brick(m, V(sinf(a) * .15f, i >= n ? .212f : .155f, -.19f - cosf(a) * .12f), V(cosf(a), 0, sinf(a)) * (.10f / n), UP * .030f, V(-sinf(a), 0, cosf(a)) * .018f, col * 1.05f);
    }
}
static void paintedWall(const Made& q, Mold& m, bool fine) { // beasts, those who hunt them, and two hands
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2], F = V(0, 0, -1);
    const int many = (int)q.v[GG_MANY];
    const u32 sd = q.seed;
    Rng r(sd, 95);
    auto deep = [&](float x, float y) { // the wall itself
        const float e = 1 - powf(tmax(fabsf(x / 1.6f), fabsf(y - 1)), 6);
        return .30f * (1 - tmax(0.0f, e)) + .05f * bumpy(V(x * 2, y * 2.5f, 0), 1, sd + 1);
    };
    net(m, fine ? 54 : 14, fine ? 34 : 9, false, F, [&](float x, float y) { return V((x - .5f) * 3.2f * (1 + .10f * bumpy(V(0, y * 3, 0), 1, sd)), y * 2 * (1 + .12f * bumpy(V(x * 4, 0, 0), 1, sd)), deep((x - .5f) * 3.2f, y * 2)); }, [&](float x, float y, vec3, vec3) { return A * (.80f + .5f * noise(V(x * 9, y * 7, 0), sd)); });
    net(m, 14, 6, false, V(0, 0, 1), [&](float x, float y) { return V((x - .5f) * 3.2f, y * 2, .30f + .35f * sinf(PI * x) * (1 - y * .7f)); }, [&](float x, float y, vec3, vec3) { return A * (.55f + .3f * noise(V(x * 5, y * 5, 3), sd)); });
    const float off = fine ? .012f : .035f;
    auto on = [&](vec3 p) { return V(p.x, p.y, deep(p.x, p.y) - off + p.z); };
    auto ink = [&](const std::vector<vec3>& p, float w, vec3 c) { // brushed on, not quite even
        const std::vector<vec3> l = curve(p, fine ? 4 : 1);
        for (size_t i = 0; i + 1 < l.size(); i++) {
            const vec3 a = l[i], b = l[i + 1], d = norm(b - a), s = V(-d.y, d.x, 0);
            const float w0 = w * (.7f + .6f * spot((int)i, 1, 9, sd)), w1 = w * (.7f + .6f * spot((int)i + 1, 1, 9, sd));
            m.quad(on(a - s * w0), on(a + s * w0), on(b + s * w1), on(b - s * w1), c * (.85f + .25f * spot((int)i, 2, 9, sd)), F);
        }
    };
    for (int i = 0; i < tmin(many, 5); i++) {
        const float x = -.90f + (i % 3) * .82f, y = i > 2 ? .80f : 1.42f + r(-.10f, .10f), k = r(.60f, .80f), g = i & 1 ? -1.0f : 1.0f;
        const vec3 c = i & 1 ? C : B;
        auto P = [&](float a, float b) { return V(x + g * a * k, y + b * k, 0); };
        ink({ P(-.5f, .05f), P(-.42f, .22f), P(-.1f, .28f), P(.18f, .42f), P(.34f, .32f), P(.50f, .12f), P(.44f, .02f), P(.30f, .02f), P(.12f, -.08f), P(-.3f, -.06f), P(-.5f, .05f) }, .026f * k, c);
        for (int j = 0; j < 4; j++) ink({ P(-.42f + j * .20f, -.04f), P(-.44f + j * .20f, -.24f), P(-.40f + j * .20f + (j & 1) * .05f, -.42f) }, .024f * k, c);
        ink({ P(.36f, .32f), P(.44f, .46f), P(.55f, .46f) }, .016f * k, c);
        ink({ P(-.5f, .08f), P(-.58f, -.05f), P(-.56f, -.20f) }, .014f * k, c);
        for (int j = 0; j < (fine ? 6 : 0); j++) ink({ P(-.40f + j * .11f, .16f), P(-.36f + j * .11f, .02f) }, .030f * k, mix(c, A, .45f));
    }
    for (int i = 0; i < 4; i++) {
        const float x = .40f + i * .27f, y = .45f + r(-.05f, .05f);
        ink({ V(x, y + .16f, 0), V(x, y, 0) }, .014f, C);
        ink({ V(x, y, 0), V(x - .06f, y - .14f, 0) }, .012f, C);
        ink({ V(x, y, 0), V(x + .07f, y - .13f, 0) }, .012f, C);
        ink({ V(x - .09f, y + .06f, 0), V(x, y + .12f, 0), V(x + .10f, y + .15f, 0) }, .011f, C);
        ink({ V(x + .10f, y - .08f, 0), V(x + .10f, y + .36f, 0) }, .007f, C);
        ink({ V(x - .014f, y + .20f, 0), V(x + .014f, y + .21f, 0) }, .030f, C);
    }
    for (int h = 0; h < 2; h++) { // held to the wall, and red blown around them
        const vec3 c = V(-1.22f + h * .40f, .40f + h * .10f, 0), pale = A * 1.15f, up = V(0, 0, -.004f);
        for (int i = 0; i < (fine ? 60 : 12); i++) {
            const float a = r(0, 6.28f), d = r(.04f, .20f), s = r(.018f, .04f);
            const vec3 p = c + V(cosf(a) * d, sinf(a) * d + .05f, 0);
            m.quad(on(p - V(s, 0, 0)), on(p - V(0, s, 0)), on(p + V(s, 0, 0)), on(p + V(0, s, 0)), B * r(.85f, 1.1f), F);
        }
        auto flat = [&](vec3 a, vec3 b, vec3 e, vec3 f) { m.quad(on(a + up), on(b + up), on(e + up), on(f + up), pale, F); };
        flat(c + V(-.040f, -.06f, 0), c + V(.040f, -.06f, 0), c + V(.050f, .035f, 0), c + V(-.050f, .035f, 0));
        for (int i = 0; i < 5; i++) {
            const bool thumb = i == 4;
            const float a = thumb ? .75f : PI * .5f + (1.5f - i) * .16f, L = thumb ? .085f : i == 0 || i == 3 ? .085f : .11f;
            const vec3 b = c + (thumb ? V(.035f, -.030f, 0) : V((i - 1.5f) * .026f, .030f, 0)), e = b + V(thumb ? cosf(a) : -cosf(a), sinf(a), 0) * L, s = V(sinf(a), thumb ? -cosf(a) : cosf(a), 0) * .010f;
            flat(b - s, b + s, e + s * .75f, e - s * .75f);
        }
    }
}
static void caveGear(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[GG_WHAT], many = (int)v[GG_MANY];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2], FE = V(.30f, .25f, .22f);
    const float worn = v[GG_WORN];
    const bool on = v[GG_LIT] > .5f;
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 91);
    auto wood = [&](int i) { return A * (.82f + .30f * spot(i, 1, 1, sd)); };
    auto lampAt = [&](vec3 p, float k) { // hangs from p
        const vec3 c = p - UP * (.20f * k);
        const int n = fine ? 14 : 6;
        ringAt(m, p - UP * (.05f * k), V(1, 0, 0), UP, .05f * k, .005f * k, n, 3, FE);
        turned(m, c + UP * (.10f * k), UP, { { -.02f * k, .062f * k, FE }, { 0, .062f * k, FE }, { .035f * k, .028f * k, FE }, { .045f * k, .028f * k, FE }, { .045f * k, 0, FE } }, n);
        m.glow = on;
        turned(m, c - UP * (.07f * k), UP, { { 0, .040f * k, C }, { .05f * k, .054f * k, mix(C, V(1, 1, .85f), .5f) }, { .11f * k, .054f * k, C }, { .155f * k, .040f * k, C } }, n);
        m.glow = false;
        turned(m, c - UP * (.12f * k), UP, { { 0, 0, FE }, { 0, .066f * k, FE }, { .04f * k, .066f * k, FE }, { .05f * k, .045f * k, FE } }, n);
        for (int i = 0; i < 4; i++) bar(m, c + round_(i * PI / 2 + .4f) * (.060f * k) - UP * (.08f * k), c + round_(i * PI / 2 + .4f) * (.060f * k) + UP * (.09f * k), .004f * k, 3, FE);
    };
    if (what == CG_PROP) {
        for (int i = 0; i < many; i++) {
            const float z = (i - (many - 1) * .5f) * 1.5f, h = 2.3f + r(-.06f, .06f), sag = worn * r(0, .10f);
            for (int two = 0; two < 2; two++) {
                const float g = two ? 1.0f : -1.0f, w = 1.2f;
                worm(m, { V(g * (w + .14f), 0, z), V(g * (w + .08f), h * .5f, z + r(-.03f, .03f)), V(g * w, h, z) }, { .125f, .115f, .11f }, fine ? 9 : 5, fine ? 5 : 2, wood(i * 3 + two));
                plank(m, V(g * (w - .02f), h - .62f, z), V(g * (w - .55f), h - .04f, z), .09f, .09f, wood(i * 3 + 8));
            }
            hose(m, { V(-1.55f, h + .10f, z), V(0, h + .10f - sag, z), V(1.55f, h + .10f, z) }, { .13f, .12f, .13f }, fine ? 9 : 5, wood(i * 5));
            if (i + 1 < many || many == 1)
                for (int k = 0; k < (fine ? 7 : 4); k++) {
                    const float x = -1.35f + 2.7f * k / (fine ? 6 : 3), up = r(0, .03f), aside = r(-.05f, .05f);
                    if (spot(i, k, 7, sd) < worn * .35f) continue;
                    plank(m, V(x, h + .26f + up, many == 1 ? z - .7f : z), V(x + aside, h + .27f, many == 1 ? z + .7f : z + 1.5f), .34f, .045f, wood(k + i * 9));
                }
            if (on && i % 2 == 0) lampAt(V(.45f, h - .02f - sag, z), 1.4f);
        }
    } else if (what == CG_RAILS) {
        const float L = many * .7f;
        for (int i = 0; i < many; i++) plank(m, V(-.52f, .05f, (i + .5f) * .7f - L * .5f + r(-.04f, .04f)), V(.52f + r(-.05f, .05f), .05f, (i + .5f) * .7f - L * .5f + r(-.05f, .05f)), .17f, .10f, wood(i));
        const vec3 c = mix(V(.42f, .42f, .44f), FE, worn);
        for (int two = 0; two < 2; two++) {
            const float x = two ? .30f : -.30f;
            brick(m, V(x, .11f, 0), V(.045f, 0, 0), V(0, .008f, 0), V(0, 0, L * .5f), c * .8f);
            brick(m, V(x, .145f, 0), V(.009f, 0, 0), V(0, .03f, 0), V(0, 0, L * .5f), c * .8f);
            brick(m, V(x, .185f, 0), V(.025f, 0, 0), V(0, .011f, 0), V(0, 0, L * .5f), c * 1.2f);
        }
    } else if (what == CG_CART) {
        Fab f(m, fine, sd, worn);
        const vec3 IR = mix(V(.36f, .36f, .38f), FE, worn * .7f);
        for (int i = 0; i < 4; i++) f.wheel(i & 1 ? .38f : -.38f, i & 2 ? .31f : -.31f, .17f, .17f, .07f, i & 2 ? 1.0f : -1.0f, IR, RUN_RAILS);
        f.brick(-.66f, .66f, -.25f, .25f, .24f, .32f, A);
        auto P = [&](int i, float in, float y) { return V((i & 1 ? 1 : -1) * (.30f + .13f * y - in), .32f + y * .62f, (i & 2 ? 1 : -1) * (.50f + .16f * y - in)); };
        static const int SIDE[4][2] = { { 0, 1 }, { 1, 3 }, { 3, 2 }, { 2, 0 } };
        for (auto& s : SIDE) {
            const vec3 a = P(s[0], 0, 0) + P(s[1], 0, 0), n = norm(V(a.x, 0, a.z));
            f.sheet(P(s[0], 0, 0), P(s[1], 0, 0), P(s[1], 0, 1), P(s[0], 0, 1), IR, n);
            f.sheet(P(s[0], .03f, 0), P(s[1], .03f, 0), P(s[1], .03f, 1), P(s[0], .03f, 1), IR * .6f, -n);
            plank(m, P(s[0], -.01f, 1), P(s[1], -.01f, 1), .06f, .05f, IR * 1.15f);
            plank(m, P(s[0], -.008f, .5f), P(s[1], -.008f, .5f), .03f, .05f, IR * .85f);
        }
        if (many > 1) { // what is in it
            m.quad(P(0, .03f, .75f), P(1, .03f, .75f), P(3, .03f, .75f), P(2, .03f, .75f), B * .7f, UP);
            for (int i = 0; i < many * (fine ? 5 : 2); i++) {
                const float s = r(.06f, .13f), x = r(-.30f, .30f), z = r(-.5f, .5f);
                const bool gold = r() < .45f;
                m.glow = on && gold;
                pillow(m, V(x, .84f + r(0, .16f) * (1 - fabsf(x) * 2), z), norm(V(r(.5f, 1), r(-.3f, .3f), r(-.5f, .5f))) * s, norm(V(r(-.3f, .3f), 1, 0)) * (s * .8f), norm(V(0, r(-.3f, .3f), 1)) * s, .55f, fine ? 7 : 4, fine ? 5 : 3, (gold ? C : B) * r(.8f, 1.1f));
                m.glow = false;
            }
        }
    } else if (what == CG_LANTERN) {
        lampAt(V(0, .37f, 0), 1.15f);
    } else if (what == CG_LAMP) {
        hose(m, { V(0, 2, 0), V(.01f, 1.4f, 0), V(0, .75f, 0) }, { .008f }, 4, FE);
        lampAt(V(0, .75f, 0), 2);
        turned(m, V(0, 1.96f, 0), UP, { { 0, .05f, FE }, { .04f, .07f, FE }, { .04f, 0, FE } }, 8);
    } else if (what == CG_LADDER) {
        const float H = many * .33f + .3f;
        for (int two = 0; two < 2; two++) worm(m, { V(two ? .24f : -.24f, 0, 0), V(two ? .23f : -.25f, H * .5f, .02f), V(two ? .21f : -.21f, H, 0) }, { .035f, .032f, .03f }, fine ? 7 : 4, fine ? 6 : 2, wood(two));
        for (int i = 0; i < many; i++) {
            const float a = r(-.02f, .02f), b = r(-.02f, .02f), y = .3f + i * .33f;
            if (spot(i, 2, 2, sd) < worn * .3f) continue;
            hose(m, { V(-.29f, y + a, -.03f), V(0, y, -.035f), V(.28f, y + b, -.03f) }, { .021f }, fine ? 6 : 4, wood(i + 5));
        }
    } else if (what == CG_BONES) { // the ribs of something big, half in the ground
        std::vector<vec3> back;
        const int n = tmax(4, many);
        for (int i = 0; i <= 5; i++) back.push_back(V(.10f * sinf(i * 1.1f), .52f + .12f * sinf(i * .6f), -.95f + i * .38f));
        for (int i = 0; i < n * 2; i++) orb(m, onLine(back, i / (n * 2.0f - 1)), .055f, fine ? 8 : 4, fine ? 5 : 3, [&](vec3 d) { return A * (.85f + .15f * d.y); });
        for (int i = 0; i < n; i++)
            for (int two = 0; two < 2; two++) {
                if (spot(i, two, 4, sd) < worn * .35f) continue;
                const vec3 p = onLine(back, (i + .5f) / n);
                const float g = two ? 1.0f : -1.0f, w = .46f * sinf(PI * (i + 1.2f) / (n + 1.6f)) + .08f, part = spot(i, two, 5, sd) < worn * .5f ? .55f : 1;
                std::vector<vec3> rib;
                for (int k = 0; k <= 5; k++) {
                    const float a = k / 5.0f * 2.5f * part;
                    rib.push_back(p + V(g * sinf(a) * w, (cosf(a) - 1) * .27f, .02f * k));
                }
                worm(m, rib, { .026f, .022f, .012f }, fine ? 6 : 3, fine ? 10 : 4, A * (.85f + .2f * spot(i, two, 6, sd)));
            }
        Mold sk;
        sk.keep = m.keep;
        skullAt(sk, worn, A, fine ? 3400 : 420, sd);
        for (Vtx& t : sk.v) t.p[2] *= 1.6f; // an animal's is longer
        spread(m, sk, V(.05f, 0, -1.45f), .3f, .42f);
        for (int i = 0; i < 5; i++) {
            const float a = r(0, 6.28f), d = r(.55f, .95f);
            const vec3 p = V(cosf(a) * d, .03f, sinf(a) * d * 1.2f), e = round_(r(0, 6.28f)) * r(.13f, .24f);
            boneAt(m, p - e, p + e, .022f, A * r(.85f, 1), fine);
        }
    } else if (what == CG_PAINT) {
        paintedWall(q, m, fine);
    } else if (what == CG_FIRE) {
        for (int i = 0; i < 11; i++) {
            const float a = 2 * PI * i / 11, s = r(.075f, .11f);
            pillow(m, round_(a) * .42f + UP * (s * .55f), round_(a) * s, UP * (s * .75f), round_(a + PI / 2) * (s * 1.1f), .7f, fine ? 9 : 5, fine ? 6 : 3, B * r(.75f, 1.1f));
        }
        for (int i = 0; i < 6; i++) {
            const float a = i * PI / 3 + r(-.2f, .2f);
            worm(m, { round_(a) * .32f + UP * .03f, round_(a) * .16f + UP * .14f, round_(a + .4f) * .03f + UP * .30f }, { .040f, .038f, .030f }, fine ? 7 : 4, fine ? 5 : 2, [&](float t, float, vec3, vec3) { return mix(A, V(.06f, .05f, .05f), smooth(.2f, .7f, t)); });
        }
        if (on) flames(m, V(0, .08f, 0), .70f, fine ? 9 : 4, fine, mix(C, V(1, .95f, .6f), .6f), C, r);
        for (int i = 0; i < 9; i++) {
            m.glow = on && i % 2;
            pillow(m, V(r(-.17f, .17f), .03f, r(-.17f, .17f)), V(.05f, 0, 0), V(0, .025f, 0), V(0, 0, .05f), .8f, 6, 3, m.glow ? C * .8f : V(.10f, .09f, .09f));
            m.glow = false;
        }
    } else if (what == CG_ORE) {
        auto P = [&](vec3 d) {
            const vec3 p = d * (.5f * (1 + .42f * bumpy(d, 1.5f, sd)));
            return V(p.x, tmax(p.y * .8f, -.16f), p.z);
        };
        net(
            m, fine ? 46 : 14, fine ? 26 : 8, true, BODY,
            [&](float u, float t) {
                const float b = PI * (t - .5f);
                return P(V(cosf(b) * cosf(2 * PI * u), sinf(b), cosf(b) * sinf(2 * PI * u)));
            },
            [&](float, float, vec3 p, vec3) { return mix(A * (.75f + .5f * noise(p * 9.0f + V(50, 50, 50), sd)), C, 1 - smooth(.02f, .055f, fabsf(bumpy(p, 3.2f, sd + 4) + .3f * bumpy(p, 1.4f, sd + 8)))); });
        for (int i = 0; i < many * (fine ? 8 : 3); i++) {
            const vec3 d = norm(r.dir() + V(0, .5f, 0));
            const float s = r(.02f, .055f);
            m.glow = on;
            shard(m, P(d) * .97f, norm(d + r.dir() * .4f), s * 1.6f, s * .6f, C, mix(C, V(1, 1, .9f), .4f), r(0, 3));
            m.glow = false;
        }
    } else if (what == CG_BRIDGE) {
        const float L = many + 1.0f;
        auto P = [&](float t, float x, float y) { return V(x + .08f * sinf(t * 5), y - .44f * L * t * (1 - t) + .11f * L, (t - .5f) * L); };
        const int n = (int)(L / .30f), step = fine ? 2 : 4, k1 = fine ? 18 : 6;
        for (int i = 0; i < n; i++) {
            const float t = (i + .5f) / n, a = r(-.012f, .012f), b = r(-.012f, .012f), c = r(-.004f, .004f);
            if (spot(i, 1, 6, sd) < worn * .3f) continue;
            plank(m, P(t, -.45f, .03f + a), P(t + c, .45f, .03f + b), .24f, .035f, wood(i));
        }
        for (int two = 0; two < 2; two++) {
            const float x = two ? .50f : -.50f;
            for (int k = 0; k < 2; k++) {
                std::vector<vec3> l;
                for (int i = 0; i <= k1; i++) l.push_back(P(i / (float)k1, x * (k ? 1.12f : 1), (float)k));
                hose(m, l, { .022f }, fine ? 5 : 3, B);
            }
            for (int i = 0; i <= n; i += step) hose(m, { P(i / (float)n, x, 0), P(i / (float)n, x * 1.12f, 1) }, { .010f }, 3, B * .9f, false);
            for (int e = 0; e < 2; e++) hose(m, { P((float)e, x * 1.12f, -.35f), P((float)e, x * 1.12f, 1.18f) }, { .075f, .07f }, fine ? 8 : 5, wood(two + e * 2));
        }
    } else if (what == CG_TNT) {
        const float wide = many > 7 ? .165f : .086f;
        for (int i = 0; i < many; i++) {
            const float a = i < 7 ? i * PI / 3 : i * 2 * PI / 9, d = !i ? 0 : i < 7 ? .056f : .111f;
            turned(m, round_(a) * d, UP, { { 0, 0, A }, { 0, .027f, A }, { .26f, .027f, A }, { .262f, .024f, A * .7f }, { .262f, 0, A * .7f } }, fine ? 12 : 6);
        }
        for (int k = 0; k < 2; k++) ringAt(m, V(0, .08f + k * .10f, 0), V(1, 0, 0), V(0, 0, 1), many > 7 ? .142f : wide, .008f, fine ? 20 : 8, 4, B);
        hose(m, curve({ V(0, .26f, 0), V(.02f, .33f, .02f), V(.08f, .36f, .05f), V(.13f, .31f, .03f) }, 4), { .005f }, 4, V(.75f, .70f, .6f));
        if (on) flames(m, V(.13f, .31f, .03f), .06f, 4, fine, V(1, 1, .8f), C, r);
    } else if (what == CG_TOOLS) {
        const vec3 IR = mix(V(.45f, .46f, .48f), FE, worn);
        worm(m, { V(-.20f, .04f, -.08f), V(-.10f, .5f, .02f), V(.02f, .96f, .12f) }, { .024f, .020f, .026f }, fine ? 8 : 5, 5, wood(1));
        worm(m, { V(-.32f, .78f, .10f), V(-.16f, .90f, .11f), V(.01f, .93f, .12f), V(.18f, .92f, .13f), V(.36f, .82f, .14f) }, { .008f, .026f, .034f, .026f, .008f }, fine ? 8 : 5, fine ? 12 : 6, IR);
        hose(m, { V(.30f, .30f, -.06f), V(.18f, .65f, .04f), V(.06f, 1.0f, .14f) }, { .019f, .018f, .020f }, fine ? 8 : 5, wood(2));
        hose(m, { V(-.01f, 1.03f, .15f), V(.13f, 1.01f, .14f) }, { .02f }, 6, wood(3));
        for (int two = 0; two < 2; two++) // the shovel's blade, hollow in front
            net(
                m, fine ? 10 : 6, fine ? 8 : 4, false, V(0, .2f, two ? 1.0f : -1.0f),
                [&](float u, float t) {
                    const float x = u * 2 - 1, w = .105f * (1 - .75f * powf(t, 5)) * (t < .1f ? .75f : 1);
                    return V(.32f + x * w + t * .05f, .36f - t * .35f, -.055f - t * .07f - .035f * x * x * (1 - t * .5f) + (two ? .008f : 0));
                },
                [&](float, float t, vec3, vec3) { return IR * (.85f + .25f * t); });
        pillow(m, V(0, .05f, .12f), V(.34f, 0, 0), V(0, .13f, 0), V(0, 0, .20f), .8f, fine ? 14 : 7, fine ? 8 : 4, B);
    } else if (what == CG_IDOL) {
        auto f = [&](vec3 p, float) {
            const float dent = (worn + .15f) * .030f * bumpy(p, 7, sd);
            p.x = fabsf(p.x);
            float d = melt(egg(p, V(0, .74f, 0), V(.24f, .25f, .20f)), egg(p, V(0, .34f, .02f), V(.22f, .26f, .18f)), .08f); // head and body
            d = melt(d, pill(p, V(0, .72f, -.18f), V(0, .64f, -.23f), .035f, .055f), .03f);                                       // nose
            d = melt(d, pill(p, V(.05f, .82f, -.19f), V(.17f, .83f, -.13f), .030f, .028f), .02f);                                 // brows
            d = melt(d, pill(p, V(.245f, .74f, 0), V(.27f, .62f, 0), .045f, .06f), .02f);
            d = melt(d, pill(p, V(.23f, .46f, 0), V(.25f, .28f, -.10f), .065f, .055f), .03f); // arms, hands on the belly
            d = melt(d, pill(p, V(.25f, .28f, -.10f), V(.05f, .27f, -.19f), .052f, .045f), .03f);
            d = melt(d, pill(p, V(.10f, .10f, -.04f), V(.18f, .09f, -.24f), .09f, .075f), .04f);
            d = carve(d, egg(p, V(.095f, .755f, -.21f), V(.045f, .032f, .06f)), .015f);
            d = carve(d, egg(p, V(0, .565f, -.21f), V(.10f, .024f, .06f)), .015f);
            return tmin(d, tmax(tmax(p.x - .30f, fabsf(p.z) - .30f), fabsf(p.y - .035f) - .035f)) + dent;
        };
        clayOf(m, V(-.42f, -.05f, -.42f), V(.42f, 1.08f, .38f), fine ? 9000 : 1200, .045f, .05f, .03f, f, [&](vec3 p, vec3, float open) { return mix(A, B, patch(p, 5, sd + 2) * (.5f + .5f * worn)) * (.45f + .55f * smooth(0, .8f, open)); });
        m.glow = on;
        for (int two = 0; two < 2; two++) orb(m, V(two ? .095f : -.095f, .755f, -.172f), .034f, fine ? 10 : 5, fine ? 7 : 4, [&](vec3) { return C; });
        m.glow = false;
        for (int i = 0; i < 7; i++) shard(m, V(sinf((i - 3) * .33f) * .20f, .93f - .014f * (i - 3) * (i - 3), 0), norm(V(sinf((i - 3) * .33f), 1, 0)), .13f, .026f, C * .8f, C, .2f);
    } else {
        skullAt(m, worn, A, fine ? 9000 : 900, sd);
        m.glow = true;
        for (int two = 0; two < (on ? 2 : 0); two++) orb(m, V(two ? .125f : -.125f, .50f, -.24f), .045f, fine ? 9 : 5, fine ? 6 : 4, [&](vec3) { return C; });
        m.glow = false;
    }
    putDown(m, out, v[GG_SIZE], sd);
}

#include "growreef.h"
#include "growflora.h"
#include "growbush.h"
#include "growsea.h"
#include "growspace.h"
#include "growworks.h"
#include "growmake.h"
#include "growsolid.h"
#include "growcowtown.h"
#include "growearth.h"
#include "growtoken.h"
#include "growcave.h"
#include "growwonder.h"
#include "growplay.h"
#include "growmarvel.h"
