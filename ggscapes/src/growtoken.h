// growtoken.h - the pieces the styles are made with: trees of balls, cones, cubes and yarn, coins, stars, pipes, light towers, crates.
// All of them are ggscapes' own. Included by growdeep.h, inside its namespace. style.h says which style uses which.
#pragma once

enum { K_TOKEN = 45 }; // its place among the kinds
enum { TK_WHAT, TK_H, TK_WIDE, TK_MORE, TK_GLOW };
enum { TO_BALLTREE, TO_TIERS, TO_CUBETREE, TO_STUDTREE, TO_PAPERTREE, TO_CURLTREE, TO_PUFF, TO_BOULDER, TO_GEM, TO_CUBES, TO_COIN, TO_STAR, TO_PIPE, TO_LOLLY, TO_CANE,
       TO_SLAB, TO_BEAM, TO_POINT, TO_CRATE, TO_PRIZE, TO_ARROW, TO_PLANET, TO_BANNER, TO_LANTERN, TO_GRAVE, TO_YARN, TO_BUTTON, TO_WIRE, TO_BRICK, TO_N };
static const char* const TOKENS[] = { "ball tree", "tree of cones", "cube tree", "stud tree", "paper tree", "curly tree", "puff bush", "boulder", "cut stone", "stack of cubes", "coin", "star", "pipe", "lollipop", "candy cane",
                                      "old slab", "light tower", "control point", "crate", "prize block", "arrow sign", "little planet", "banner", "paper lantern", "gravestone", "ball of yarn", "button", "wire pyramid", "stud brick" };
static const Knob TOKEN[] = {
    { "what", 0, TO_N - 1, 1, 0, TOKENS },
    { "height, m", .2f, 40, .1f, 0, 0 },
    { "width", .4f, 2.5f, .01f, 0, 0 },
    { "how much on it", 0, 1, .01f, 0, 0 },
    { "it gives light", 0, 1, 1, 0, NOYES },
};
static void roundBall(Mold& m, vec3 c, vec3 r, int n, int rows, vec3 col) { // with soft light, not face by face
    auto put = [&](int i, int j) {
        const float a = 2 * PI * (i % n) / n, b = -PI / 2 + PI * j / rows;
        const vec3 d = V(cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b)), k = norm(V(d.x / r.x, d.y / r.y, d.z / r.z)), p = c + V(d.x * r.x, d.y * r.y, d.z * r.z);
        Vtx t = { { p.x, p.y, p.z }, { (int8_t)(k.x * 127), (int8_t)(k.y * 127), (int8_t)(k.z * 127), (int8_t)(m.glow ? 127 : 0) }, { (u8)(clampf(col.x, 0, 1) * 255), (u8)(clampf(col.y, 0, 1) * 255), (u8)(clampf(col.z, 0, 1) * 255), (u8)(m.keep ? 255 : 0) } };
        m.v.push_back(t);
    };
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < n; i++) {
            if (j) put(i, j), put(i + 1, j + 1), put(i + 1, j);
            if (j < rows - 1) put(i, j), put(i, j + 1), put(i + 1, j + 1);
        }
}
// A flat outline (seen from its middle no edge hides another) with some thickness, facing z
static void cutOut(Mold& m, vec3 mid, const std::vector<vec3>& o, float thick, float puff, vec3 front, vec3 edge) {
    const vec3 z = V(0, 0, thick * .5f);
    for (size_t i = 0; i < o.size(); i++) {
        const vec3 a = mid + o[i], b = mid + o[(i + 1) % o.size()];
        for (float s : { 1.0f, -1.0f }) m.tri(mid + V(0, 0, s * (thick * .5f + puff)), a + z * s, b + z * s, front, V(0, 0, s));
        m.quad(a - z, b - z, b + z, a + z, edge, (a + b) * .5f - mid);
    }
}
static void token(const Made& q, Mold& m, bool fine) {
    const float H = q.v[TK_H], W = H * .28f * q.v[TK_WIDE], more = q.v[TK_MORE];
    const bool lit = q.v[TK_GLOW] > .5f;
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2];
    const int n = fine ? 16 : 7, rows = fine ? 10 : 5, few = fine ? 10 : 5;
    Rng rn(q.seed, 71);
    auto shine = [&](bool on) { m.glow = on && lit; };
    auto ring = [&](vec3 c, vec3 x, vec3 y, float r, float t, vec3 col, int seg) {
        for (int i = 0; i < seg; i++) {
            const float a = 2 * PI * i / seg, b = 2 * PI * (i + 1) / seg;
            m.tube(c + x * (cosf(a) * r) + y * (sinf(a) * r), c + x * (cosf(b) * r) + y * (sinf(b) * r), t, t, fine ? 8 : 4, col, false);
        }
    };
    const vec3 X = V(1, 0, 0), Y = V(0, 1, 0), Z = V(0, 0, 1);
    switch ((int)q.v[TK_WHAT]) {
    case TO_BALLTREE: {
        m.tube(V(0, 0, 0), V(0, H * .5f, 0), W * .20f, W * .12f, few, B);
        m.tube(V(0, 0, 0), V(0, H * .05f, 0), W * .34f, W * .19f, few, B);
        roundBall(m, V(0, H * .68f, 0), V(W, H * .32f, W), n, rows, A);
        const int k = 2 + (int)(more * 5);
        for (int i = 0; i < k; i++) {
            const float a = i * 2.4f + rn(-.3f, .3f), r = W * rn(.42f, .62f);
            roundBall(m, V(cosf(a) * W * .72f, H * rn(.50f, .78f), sinf(a) * W * .72f), V(r, r * .92f, r), n, rows, A * rn(.93f, 1.07f));
        }
        shine(true);
        for (int i = 0; i < (int)(more * 9); i++) { // fruit
            const float a = i * 2.39996f, b = rn(-.5f, .6f);
            roundBall(m, V(cosf(a) * cosf(b) * W * 1.02f, H * (.68f + .32f * sinf(b)), sinf(a) * cosf(b) * W * 1.02f), V(W, W, W) * .13f, 8, 5, C);
        }
        break;
    }
    case TO_TIERS: {
        const int k = 3 + (int)(more * 3);
        m.tube(V(0, 0, 0), V(0, H * .25f, 0), W * .20f, W * .17f, few, B);
        for (int i = 0; i < k; i++) {
            const float t = (float)i / k, y0 = H * (.16f + .70f * t), r = W * (1.12f - .72f * t);
            m.tube(V(0, y0, 0), V(0, tmin(H * .97f, y0 + H * .34f), 0), r, 0, n, A * (.90f + .20f * t));
            m.tube(V(0, y0 - H * .025f, 0), V(0, y0, 0), r * .93f, r, n, A * .72f);
        }
        shine(true);
        m.tube(V(0, H * .95f, 0), V(0, H, 0), W * .10f, 0, 6, C);
        break;
    }
    case TO_CUBETREE: {
        m.box(V(-W * .17f, 0, -W * .17f), V(W * .17f, H * .5f, W * .17f), B);
        m.box(V(-W, H * .40f, -W), V(W, H * .70f, W), A);
        m.box(V(-W * .62f, H * .70f, -W * .62f), V(W * .62f, H * .95f, W * .62f), A * 1.08f);
        shine(true);
        for (int i = 0; i < (int)(more * 8); i++) {
            const float a = floorf(rn(0, 3.99f)) * PI / 2, s = W * .13f, u = rn(-.8f, .8f) * W;
            const vec3 p = V(cosf(a) * W - sinf(a) * u, H * rn(.44f, .66f), sinf(a) * W + cosf(a) * u);
            m.box(p - V(s, s, s), p + V(s, s, s), C);
        }
        break;
    }
    case TO_STUDTREE: {
        const int k = 3 + (int)(more * 3);
        auto studs = [&](float y, float r, vec3 c) {
            for (int i = 0; i < 4 && fine; i++) m.tube(V((i & 1 ? .42f : -.42f) * r, y, (i & 2 ? .42f : -.42f) * r), V((i & 1 ? .42f : -.42f) * r, y + H * .025f, (i & 2 ? .42f : -.42f) * r), W * .11f, W * .11f, 8, c);
        };
        m.tube(V(0, 0, 0), V(0, H * .22f, 0), W * .26f, W * .26f, n, B);
        for (int i = 0; i < k; i++) {
            const float t = (float)i / k, y0 = H * (.20f + .74f * t), r = W * (1 - .78f * t);
            m.tube(V(0, y0, 0), V(0, y0 + H * .74f / k * .96f, 0), r, r * .84f, n, A * (.95f + .1f * t));
            studs(y0 + H * .74f / k * .96f, r * .84f, A);
        }
        shine(true);
        m.tube(V(0, H * .94f, 0), V(0, H, 0), W * .13f, W * .13f, 8, C);
        break;
    }
    case TO_PAPERTREE: {
        const int planes = 2 + (int)(more * 2);
        for (int i = 0; i < planes; i++) {
            const size_t from = m.v.size();
            std::vector<vec3> o;
            for (int j = 0; j < 20; j++) {
                const float a = 2 * PI * j / 20, r = 1 + (j & 1 ? .10f : -.06f);
                o.push_back(V(cosf(a) * W * r, sinf(a) * H * .33f * r, 0));
            }
            cutOut(m, V(0, H * .65f, 0), o, H * .008f, 0, A * (1 - .07f * i), C);
            cutOut(m, V(0, H * .2f, 0), { V(-W * .16f, -H * .2f, 0), V(W * .16f, -H * .2f, 0), V(W * .07f, H * .2f, 0), V(-W * .07f, H * .2f, 0) }, H * .010f, 0, B, C);
            const float a = PI * i / planes, c = cosf(a), s = sinf(a);
            for (size_t j = from; j < m.v.size(); j++) {
                Vtx& v = m.v[j];
                const float x = v.p[0], z = v.p[2], nx = v.n[0], nz = v.n[2];
                v.p[0] = x * c + z * s, v.p[2] = z * c - x * s, v.n[0] = (int8_t)(nx * c + nz * s), v.n[2] = (int8_t)(nz * c - nx * s);
            }
        }
        break;
    }
    case TO_CURLTREE: {
        const int seg = fine ? 46 : 14;
        const float turns = 1.1f + more * 1.3f;
        vec3 last = V(0, 0, 0);
        auto at = [&](float t) { // up, over, and round and round
            if (t < .5f) return V(W * .35f * sinf(t * 2 * PI) * .6f, H * .74f * (t * 2), 0);
            const float u = (t - .5f) * 2, a = PI - u * turns * 2 * PI, r = W * .80f * (1 - .86f * u);
            return V(W * .80f + cosf(a) * r, H * .74f + sinf(a) * r * .95f, 0) + V(0, 0, u * W * .1f);
        };
        for (int i = 0; i < seg; i++) {
            const vec3 p = at((i + 1.0f) / seg);
            const float r0 = W * .20f * (1 - .80f * i / seg), r1 = W * .20f * (1 - .80f * (i + 1) / seg);
            m.tube(last, p, r0, r1, fine ? 8 : 5, i * 3 / seg < 1 ? B : A * (.85f + .3f * i / seg), i == seg - 1);
            last = p;
        }
        shine(true);
        roundBall(m, last, V(W, W, W) * .12f, few, 6, C);
        break;
    }
    case TO_PUFF:
        for (int i = 0; i < 3 + (int)(more * 4); i++) {
            const float a = i * 2.4f, r = H * (i ? rn(.36f, .46f) : .5f);
            roundBall(m, V(cosf(a) * W * (i ? 1.3f : 0), r * .82f, sinf(a) * W * (i ? 1.3f : 0)), V(r * 1.15f, r, r * 1.15f) * (.7f + .3f * q.v[TK_WIDE]), n, rows, i == 1 ? B : A * rn(.95f, 1.05f));
        }
        shine(true);
        for (int i = 0; i < (int)(more * 6); i++) roundBall(m, V(cosf(i * 1.9f) * W * .8f, H * .86f, sinf(i * 1.9f) * W * .8f), V(H, H, H) * .06f, 7, 5, C);
        break;
    case TO_BOULDER:
        roundBall(m, V(0, H * .42f, 0), V(H * .62f * q.v[TK_WIDE], H * .56f, H * .55f * q.v[TK_WIDE]), n, rows, A);
        for (int i = 0; i < 1 + (int)(more * 3); i++) {
            const float r = H * rn(.18f, .30f);
            roundBall(m, V(cosf(i * 2.1f) * H * .62f * q.v[TK_WIDE], r * .7f, sinf(i * 2.1f) * H * .60f * q.v[TK_WIDE]), V(r * 1.2f, r, r * 1.1f), n, rows, i & 1 ? A : B);
        }
        break;
    case TO_GEM:
        m.ball(V(0, H * .42f, 0), V(H * .60f * q.v[TK_WIDE], H * .60f, H * .54f * q.v[TK_WIDE]), 6, 4, A, .22f + .2f * more, q.seed, .12f);
        m.ball(V(H * .55f * q.v[TK_WIDE], H * .16f, H * .2f), V(H, H, H) * .24f, 5, 3, B, .3f, q.seed + 3, .12f);
        break;
    case TO_CUBES: {
        const float s = H * .5f * q.v[TK_WIDE];
        m.box(V(-s, 0, -s), V(s, H * .55f, s * .8f), A);
        m.box(V(-s * .4f, H * .5f, -s * .8f), V(s * .9f, H, s * .5f), A * 1.07f);
        for (int i = 0; i < 1 + (int)(more * 4); i++) {
            const float a = rn(0, 2 * PI), r = H * rn(.10f, .20f);
            const vec3 p = V(cosf(a) * s * 1.35f, r, sinf(a) * s * 1.35f);
            m.box(p - V(r, r, r), p + V(r, r, r), i & 1 ? A : B);
        }
        break;
    }
    case TO_COIN: {
        const float R = H * .5f, w = R * q.v[TK_WIDE], t = R * .11f;
        const size_t from = m.v.size();
        shine(true);
        m.tube(V(0, R, -t), V(0, R, t), R * .84f, R * .84f, fine ? 28 : 12, A);
        m.tube(V(0, R, -t * 1.6f), V(0, R, t * 1.6f), R, R, fine ? 28 : 12, B, false);
        for (float s : { -1.0f, 1.0f }) {
            for (int i = 0, k = fine ? 28 : 12; i < k; i++) {
                const float a = 2 * PI * i / k, b = 2 * PI * (i + 1) / k;
                const vec3 p = V(cosf(a), sinf(a), 0), r = V(cosf(b), sinf(b), 0), o = V(0, R, s * t * 1.6f);
                m.quad(o + p * (R * .84f), o + r * (R * .84f), o + r * R, o + p * R, B, V(0, 0, s));
            }
            m.box(V(-R * .13f, R * (.62f - .2f * more), s * t * 1.3f - t * .3f), V(R * .13f, R * (1.38f + .2f * more), s * t * 1.3f + t * .3f), C);
        }
        for (size_t j = from; j < m.v.size(); j++) m.v[j].p[0] *= w / R;
        break;
    }
    case TO_STAR: {
        std::vector<vec3> o;
        const int k = 5 + (int)(more * 3);
        for (int i = 0; i < k * 2; i++) {
            const float a = PI / 2 + PI * i / k, r = H * .5f * (i & 1 ? .52f : 1);
            o.push_back(V(cosf(a) * r * (.6f + .4f * q.v[TK_WIDE]), sinf(a) * r, 0));
        }
        shine(true);
        cutOut(m, V(0, H * .5f, 0), o, H * .12f, H * .13f, A, B);
        m.glow = false;
        for (float s : { -1.0f, 1.0f })
            for (float e : { -1.0f, 1.0f }) roundBall(m, V(e * H * .075f, H * .54f, s * H * .155f), V(H * .025f, H * .065f, H * .03f), 8, 6, C);
        break;
    }
    case TO_PIPE: {
        const float r = H * .36f * q.v[TK_WIDE], lip = H * (.20f + .14f * more);
        m.tube(V(0, 0, 0), V(0, H - lip, 0), r, r, n + 4, A);
        m.tube(V(0, H - lip, 0), V(0, H, 0), r * 1.2f, r * 1.2f, n + 4, A * 1.06f, false);
        m.tube(V(0, H - lip, 0), V(0, H - lip + .001f, 0), r * 1.2f, r, n + 4, B, true);
        for (int i = 0; i < n + 4; i++) {
            const float a = 2 * PI * i / (n + 4), b = 2 * PI * (i + 1) / (n + 4);
            const vec3 p = V(cosf(a), 0, sinf(a)), e = V(cosf(b), 0, sinf(b)), t = V(0, H, 0), d = V(0, H * .72f, 0);
            m.quad(t + p * r, t + e * r, t + e * (r * 1.2f), t + p * (r * 1.2f), A * 1.12f, Y);
            m.quad(t + p * r, t + e * r, d + e * r, d + p * r, B, -(p + e));
        }
        shine(true);
        m.tube(V(0, H * .72f, 0), V(0, H * .73f, 0), r, r, n + 4, C);
        break;
    }
    case TO_LOLLY: {
        const float R = H * .27f * q.v[TK_WIDE], y = H - R, t = R * .20f;
        m.tube(V(0, 0, 0), V(0, y, 0), H * .022f, H * .022f, few, C);
        const int k = fine ? 48 : 16;
        const float wind = 2 + more * 5;
        const int rr = fine ? 6 : 3;
        shine(true);
        for (float s : { -1.0f, 1.0f })
            for (int i = 0; i < k; i++)
                for (int j = 0; j < rr; j++) {
                    auto P = [&](int a, int b) {
                        const float u = 2 * PI * a / k, r = R * b / rr;
                        return V(cosf(u) * r, y + sinf(u) * r, s * t * sqrtf(tmax(0.0f, 1.25f - (float)(b * b) / (rr * rr))));
                    };
                    const float w = i / (float)k * 4 + (j + .5f) / rr * wind * .4f;
                    m.quad(P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1), w - floorf(w) < .5f ? A : B, V(0, 0, s));
                }
        for (int i = 0; i < k; i++) {
            const float a = 2 * PI * i / k, b = 2 * PI * (i + 1) / k, z = t * .5f;
            const vec3 p = V(cosf(a) * R, y + sinf(a) * R, 0), e = V(cosf(b) * R, y + sinf(b) * R, 0);
            m.quad(p - Z * z, e - Z * z, e + Z * z, p + Z * z, A * .92f, p - V(0, y, 0));
        }
        break;
    }
    case TO_CANE: {
        const int seg = fine ? 40 : 16;
        const float R = H * .16f * q.v[TK_WIDE], r = H * .045f, top = H - R - r;
        auto at = [&](float t) { return t < .62f ? V(0, top * t / .62f, 0) : V(R - cosf((t - .62f) / .38f * PI * 1.1f) * R, top + sinf((t - .62f) / .38f * PI * 1.1f) * R, 0); };
        shine(true);
        for (int i = 0; i < seg; i++) {
            const float w = i * (4 + more * 8) / seg;
            m.tube(at((float)i / seg), at((i + 1.0f) / seg), r, r, few, w - floorf(w) < .5f ? A : B, i == 0 || i == seg - 1);
        }
        m.glow = false;
        m.tube(V(0, 0, 0), V(0, H * .03f, 0), r * 2.2f, r * 1.4f, few, C);
        break;
    }
    case TO_SLAB: { // cut metal somebody left standing, with light in its seams
        const float t = W * .55f;
        const vec3 lo[4] = { V(-W, 0, -t), V(W, 0, -t), V(W, 0, t), V(-W, 0, t) }, hi[4] = { V(-W * .55f, H * .84f, -t * .55f), V(W * .75f, H, -t * .55f), V(W * .75f, H, t * .55f), V(-W * .55f, H * .84f, t * .55f) };
        for (int i = 0; i < 4; i++) m.quad(lo[i], lo[(i + 1) % 4], hi[(i + 1) % 4], hi[i], i & 1 ? A * .86f : A, (lo[i] + lo[(i + 1) % 4]) * .5f);
        m.quad(hi[0], hi[1], hi[2], hi[3], A * 1.1f, Y);
        for (float s : { -1.0f, 1.0f }) { // plates over plates
            auto on = [&](float u, float y) { return V(lerpf(lerpf(-W, W, u), lerpf(-W * .55f, W * .75f, u), y), H * y * lerpf(.84f, 1, u), s * (lerpf(t, t * .55f, y) + H * .006f)); };
            m.quad(on(.12f, .06f), on(.44f, .06f), on(.44f, .90f), on(.12f, .80f), B, V(0, 0, s));
            m.quad(on(.56f, .20f), on(.90f, .20f), on(.90f, .94f), on(.56f, .94f), B * .92f, V(0, 0, s));
            shine(true);
            m.quad(on(.475f, .04f), on(.525f, .04f), on(.525f, .97f), on(.475f, .97f), C, V(0, 0, s));
            for (int i = 0; i < 1 + (int)(more * 4); i++) m.quad(on(.56f, .10f + .02f * i), on(.90f, .10f + .02f * i), on(.90f, .108f + .02f * i), on(.56f, .108f + .02f * i), C, V(0, 0, s));
            m.glow = false;
        }
        break;
    }
    case TO_BEAM: { // three fins, and light going up between them
        const float r = H * .10f * q.v[TK_WIDE];
        m.tube(V(0, 0, 0), V(0, H * .04f, 0), r * 2.6f, r * 2.2f, 6, A);
        m.tube(V(0, H * .04f, 0), V(0, H * .08f, 0), r * 1.7f, r * 1.3f, 6, B);
        const int k = 3 + (int)(more * 3);
        for (int i = 0; i < k; i++) {
            const float a = 2 * PI * i / k;
            const vec3 d = V(cosf(a), 0, sinf(a)), s = V(-sinf(a), 0, cosf(a)) * (r * .22f);
            const vec3 p[4] = { d * (r * 1.9f), d * (r * .62f) + Y * (H * .10f), d * (r * .55f) + Y * (H * .52f), d * (r * 1.55f) + Y * (H * .38f) };
            m.quad(p[0] + s, p[1] + s, p[2] + s, p[3] + s, A, s);
            m.quad(p[0] - s, p[1] - s, p[2] - s, p[3] - s, A, -s);
            for (int j = 0; j < 4; j++) m.quad(p[j] - s, p[(j + 1) % 4] - s, p[(j + 1) % 4] + s, p[j] + s, B, (p[j] + p[(j + 1) % 4]) * .5f - (p[0] + p[1] + p[2] + p[3]) * .25f);
        }
        shine(true);
        m.tube(V(0, H * .08f, 0), V(0, H, 0), r * .26f, r * .10f, 8, C);
        break;
    }
    case TO_POINT: { // a round of floor somebody has to stand on
        const float r = H * 1.6f * q.v[TK_WIDE];
        m.tube(V(0, 0, 0), V(0, H * .10f, 0), r, r * .94f, fine ? 32 : 12, B);
        m.tube(V(0, H * .10f, 0), V(0, H * .13f, 0), r * .80f, r * .78f, fine ? 32 : 12, A);
        m.tube(V(0, H * .13f, 0), V(0, H * .15f, 0), r * .34f, r * .32f, fine ? 24 : 10, B * 1.2f);
        for (int i = 0; i < 8; i++) {
            const float a = 2 * PI * i / 8, b = a + .16f, r0 = r * .84f, r1 = r * .93f;
            m.quad(V(cosf(a) * r0, H * .115f, sinf(a) * r0), V(cosf(a) * r1, H * .115f, sinf(a) * r1), V(cosf(b) * r1, H * .115f, sinf(b) * r1), V(cosf(b) * r0, H * .115f, sinf(b) * r0), C, Y);
        }
        shine(true);
        m.tube(V(0, H * .15f, 0), V(0, H * .15f + H * .75f * (.4f + .6f * more), 0), r * .035f, r * .035f, 8, C);
        ring(V(0, H * .74f, 0), X, Z, r * .20f, H * .02f, C, fine ? 20 : 8);
        m.tube(V(0, H * .62f, 0), V(0, H, 0), r * .13f, 0, 4, A);
        m.tube(V(0, H * .62f, 0), V(0, H * .48f, 0), r * .13f, 0, 4, A);
        break;
    }
    case TO_CRATE: {
        const float s = H * .5f * q.v[TK_WIDE], b = H * .10f;
        m.box(V(-s + b * .4f, b * .4f, -s + b * .4f), V(s - b * .4f, H - b * .4f, s - b * .4f), A);
        for (float x : { -1.0f, 1.0f })
            for (float z : { -1.0f, 1.0f }) {
                m.box(V(x * s - (x > 0 ? b : 0), 0, z * s - (z > 0 ? b : 0)), V(x * s + (x < 0 ? b : 0), H, z * s + (z < 0 ? b : 0)), B);
                const float y = x > 0 ? H - b : 0;
                m.box(V(-s, y, z * s - (z > 0 ? b : 0)), V(s, y + b, z * s + (z < 0 ? b : 0)), B);
                m.box(V(z * s - (z > 0 ? b : 0), y, -s), V(z * s + (z < 0 ? b : 0), y + b, s), B);
            }
        for (int i = 1; i < 2 + (int)(more * 4); i++) // seams between the boards
            for (float z : { -1.0f, 1.0f }) {
                const float y = H * i / (2.0f + (int)(more * 4)), e = s - b * .36f;
                m.box(V(-s + b, y - b * .07f, z * e - b * .04f), V(s - b, y + b * .07f, z * e + b * .04f), A * .55f);
                m.box(V(z * e - b * .04f, y - b * .07f, -s + b), V(z * e + b * .04f, y + b * .07f, s - b), A * .55f);
            }
        shine(true);
        for (float z : { -1.0f, 1.0f }) m.box(V(-s * .3f, H * .42f, z * s * .97f - b * .1f), V(s * .3f, H * .60f, z * s * .97f + b * .1f), C);
        break;
    }
    case TO_PRIZE: {
        const float s = H * .5f, w = s * q.v[TK_WIDE], b = s * .12f;
        m.box(V(-w, 0, -w), V(w, H, w), A);
        shine(true);
        for (int f = 0; f < 4; f++) {
            const float a = f * PI / 2;
            const vec3 o = V(sinf(a), 0, cosf(a)), u = V(cosf(a), 0, -sinf(a)), c = o * (w * 1.015f) + Y * s;
            const float k = s * (.30f + .22f * more);
            m.quad(c + u * k, c + Y * k, c - u * k, c - Y * k, C, o);
            m.quad(c + u * (k * .45f) + o * .004f, c + Y * (k * .45f) + o * .004f, c - u * (k * .45f) + o * .004f, c - Y * (k * .45f) + o * .004f, A, o);
        }
        m.glow = false;
        for (int i = 0; i < 8; i++) {
            const vec3 p = V((i & 1 ? 1 : -1) * w * .97f, i & 2 ? H * .985f - b : b + H * .015f, (i & 4 ? 1 : -1) * w * .97f);
            m.box(p - V(b, b, b), p + V(b, b, b), B);
        }
        break;
    }
    case TO_ARROW: {
        const float w = H * .42f * q.v[TK_WIDE];
        m.tube(V(0, 0, 0), V(0, H * .98f, 0), H * .035f, H * .03f, 6, B);
        for (int i = 0; i < 1 + (int)(more * 2.99f); i++) {
            const float s = i & 1 ? -1.0f : 1.0f, y = H * (.80f - .23f * i), h = H * .09f;
            cutOut(m, V(w * .25f, y, H * .045f), { V(-w * .8f, -h, 0), V(w * .5f, -h, 0), V(w * .85f, 0, 0), V(w * .5f, h, 0), V(-w * .8f, h, 0) }, H * .025f, 0, i & 1 ? C : A, B);
            if (s < 0)
                for (size_t j = m.v.size() - 60; j < m.v.size(); j++) m.v[j].p[0] = -m.v[j].p[0], m.v[j].n[0] = (int8_t)-m.v[j].n[0];
        }
        break;
    }
    case TO_PLANET: {
        const float R = H * .40f;
        roundBall(m, V(0, H * .5f, 0), V(R, R, R), fine ? 28 : 10, fine ? 18 : 7, A);
        for (int i = 0; i < 4 + (int)(more * 8); i++) { // lands on it
            const vec3 d = rn.dir();
            const float r = R * rn(.18f, .38f);
            roundBall(m, V(0, H * .5f, 0) + d * (R - r * .82f), V(r, r, r), n, rows, B);
        }
        shine(true);
        ring(V(0, H * .5f, 0), norm(V(1, .28f, 0)), Z, R * (1.12f + .35f * q.v[TK_WIDE]), R * .06f, C, fine ? 40 : 14);
        break;
    }
    case TO_BANNER: {
        const float w = H * .22f * q.v[TK_WIDE], top = H * .96f, L = H * (.42f + .4f * more);
        const int k = fine ? 16 : 6;
        m.tube(V(0, 0, 0), V(0, H, 0), H * .013f, H * .009f, 6, C);
        auto at = [&](float u, float t) { return V(w * u + H * .012f, top - L * t * (1 - .12f * u), sinf(t * 7 + u * 2 + rn.s % 7) * w * .18f * t + u * w * .3f); };
        for (int i = 0; i < k; i++)
            for (int j = 0; j < 4; j++) {
                const vec3 p[4] = { at(j / 4.0f, (float)i / k), at((j + 1) / 4.0f, (float)i / k), at((j + 1) / 4.0f, (i + 1.0f) / k), at(j / 4.0f, (i + 1.0f) / k) };
                const vec3 c = i % 5 == 3 && j ? B : A;
                shine(i % 5 == 3 && j);
                m.quad(p[0], p[1], p[2], p[3], c, Z);
                m.quad(p[0], p[1], p[2], p[3], c, -Z);
            }
        break;
    }
    case TO_LANTERN: {
        const float r = H * .15f * q.v[TK_WIDE], x = H * .26f, y = H * .66f;
        m.tube(V(0, 0, 0), V(0, H, 0), H * .018f, H * .014f, 6, B);
        m.tube(V(0, H * .97f, 0), V(x, H * .97f, 0), H * .012f, H * .010f, 6, B);
        m.tube(V(x, H * .97f, 0), V(x, y + r, 0), H * .003f, H * .003f, 4, B);
        shine(true);
        const int k = 4 + (int)(more * 6);
        for (int i = 0; i < k; i++) {
            auto R = [&](float t) { return r * (.42f + .58f * sinf(t * PI)); };
            const float a = (float)i / k, b = (i + 1.0f) / k, y0 = y - r + 2 * r * a, y1 = y - r + 2 * r * b, ym = (y0 + y1) * .5f;
            m.tube(V(x, y0, 0), V(x, ym, 0), R(a), R((a + b) * .5f) * 1.06f, n, A, false);
            m.tube(V(x, ym, 0), V(x, y1, 0), R((a + b) * .5f) * 1.06f, R(b), n, A * .94f, false);
        }
        m.glow = false;
        for (float s : { -1.0f, 1.0f }) m.tube(V(x, y + s * r, 0), V(x, y + s * r * 1.12f, 0), r * .44f, r * .40f, n, C);
        break;
    }
    case TO_GRAVE: {
        const float w = H * .33f * q.v[TK_WIDE], t = H * .09f;
        std::vector<vec3> o = { V(-w, -H * .5f, 0), V(w, -H * .5f, 0) };
        for (int i = 0; i <= (fine ? 10 : 4); i++) {
            const float a = PI * i / (fine ? 10 : 4);
            o.push_back(V(cosf(a) * w, H * .5f - w + sinf(a) * w, 0));
        }
        cutOut(m, V(0, H * .5f, 0), o, t * 2, 0, A, A * .8f);
        shine(true);
        for (float s : { -1.0f, 1.0f }) {
            m.box(V(-w * .09f, H * .40f, s * t * 1.03f - t * .05f), V(w * .09f, H * (.70f + .12f * more), s * t * 1.03f + t * .05f), C);
            m.box(V(-w * .36f, H * .60f, s * t * 1.03f - t * .05f), V(w * .36f, H * .66f, s * t * 1.03f + t * .05f), C);
        }
        m.glow = false;
        m.ball(V(0, 0, t * 2.4f), V(w * 1.3f, H * .10f, H * .34f), 10, 4, B, .12f, q.seed);
        break;
    }
    case TO_YARN: {
        const float R = H * .42f;
        const vec3 c = V(0, R, 0);
        roundBall(m, c, V(R * (.8f + .2f * q.v[TK_WIDE]), R, R) * .95f, n, rows, A * .82f);
        for (int i = 0; i < 6 + (int)(more * 8); i++) { // thread, wound this way and that
            const vec3 d = rn.dir(), x = norm(cross(d, fabsf(d.y) < .9f ? Y : X)), y = cross(d, x);
            const float o = rn(-.55f, .55f);
            ring(c + d * (R * o), x, y, R * sqrtf(1 - o * o) * .97f, R * .055f, A * rn(.92f, 1.12f), fine ? 26 : 9);
        }
        for (float s : { -1.0f, 1.0f }) {
            const vec3 a = V(-s * R * .9f, R * .45f, -R * .5f), b = V(s * R * .95f, H * 1.0f, R * .25f);
            m.tube(a, b, R * .035f, R * .035f, 6, B);
            roundBall(m, b, V(R, R, R) * .09f, 8, 6, C);
        }
        break;
    }
    case TO_BUTTON: { // a coat button on its edge
        const float R = H * .5f, t = R * .16f;
        const vec3 c = V(0, R, 0);
        m.tube(c - Z * t, c + Z * t, R * .88f, R * .88f, fine ? 28 : 12, A);
        ring(c, X, Y, R * .88f, R * .12f, A * 1.08f, fine ? 28 : 12);
        const int k = more < .5f ? 2 : 4;
        for (float s : { -1.0f, 1.0f })
            for (int i = 0; i < k; i++) {
                const float a = 2 * PI * i / k + (k == 4 ? PI / 4 : 0);
                const vec3 p = c + V(cosf(a), sinf(a), 0) * (R * .28f * q.v[TK_WIDE]) + Z * (s * t);
                m.tube(p, p + Z * (s * t * .08f), R * .11f, R * .11f, fine ? 12 : 6, C);
            }
        m.tube(c + V(-R * .3f, -R * .3f, t * 1.3f), c + V(R * .3f, R * .3f, t * 1.3f), R * .05f, R * .05f, 6, B);
        break;
    }
    case TO_WIRE: {
        const float w = H * .62f * q.v[TK_WIDE];
        const vec3 top = V(0, H, 0), p[4] = { V(-w, 0, -w), V(w, 0, -w), V(w, 0, w), V(-w, 0, w) };
        for (int i = 0; i < 4; i++) m.tri(p[i] * .97f, p[(i + 1) % 4] * .97f, top * .97f, A, (p[i] + p[(i + 1) % 4]) * .5f + V(0, H * .3f, 0));
        shine(true);
        for (int i = 0; i < 4; i++) {
            m.tube(p[i], p[(i + 1) % 4], H * .012f, H * .012f, 5, C);
            m.tube(p[i], top, H * .012f, H * .012f, 5, C);
            for (int j = 1; j < 2 + (int)(more * 6); j++) {
                const float t = j / (2.0f + (int)(more * 6));
                m.tube(mix(p[i], top, t), mix(p[(i + 1) % 4], top, t), H * .007f, H * .007f, 4, B);
            }
        }
        break;
    }
    default: { // a brick with studs
        const float h = H * .82f, u = H * .42f * q.v[TK_WIDE];
        const int nx = 2 + (int)(more * 2) * 2, nz = 2;
        m.box(V(-u * nx, 0, -u * nz), V(u * nx, h, u * nz), A);
        for (int z = 0; z < nz; z++)
            for (int x = 0; x < nx; x++) {
                const vec3 p = V(u * (2 * x + 1 - nx), h, u * (2 * z + 1 - nz));
                shine(true);
                m.tube(p, p + V(0, H - h, 0), u * .62f, u * .62f, fine ? 14 : 6, lit ? C : A * 1.05f);
            }
        m.glow = false;
        m.box(V(-u * nx * 1.002f, 0, -u * nz * 1.002f), V(u * nx * 1.002f, h * .03f, u * nz * 1.002f), B);
    }
    }
    m.glow = false;
    // no two are quite the same
    const float a = rn(-.06f, .06f), c = cosf(a), s = sinf(a), k = rn(.96f, 1.04f), lean = rn(-.02f, .02f);
    for (Vtx& v : m.v) {
        const float x = v.p[0] * k + v.p[1] * lean, z = v.p[2] * k, nx = v.n[0], nz = v.n[2];
        v.p[0] = x * c + z * s;
        v.p[2] = z * c - x * s;
        v.n[0] = (int8_t)clampf(nx * c + nz * s, -127, 127);
        v.n[2] = (int8_t)clampf(nz * c - nx * s, -127, 127);
    }
}
