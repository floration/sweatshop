// growflora.h - flowers that look like the flower they are named after. growbush.h goes on with bushes, climbers, cacti and what lies on
// the ground. Included by growdeep.h, whose tools it uses, before growsea.h, which knows what moves. shaders/mesh.vert lets the wind move them.
#pragma once

enum { K_PLANT = 3, K_FLOWER = 31, K_BUSH = 32, K_CACTUS = 33, K_LITTER = 34 }; // their places among the kinds

// ---- tools
struct Axes { // ax is where a flower looks. y points down when it looks sideways
    vec3 ax, x, y;
    vec3 at(float a) const { return x * cosf(a) + y * sinf(a); }
};
static Axes axes(vec3 d) {
    Axes f;
    f.ax = norm(d);
    f.x = norm(cross(f.ax, fabsf(f.ax.y) < .95f ? UP : V(1, 0, 0)));
    f.y = cross(f.ax, f.x);
    return f;
}
struct Petal {
    float L, W;       // how long and how wide
    float open, curl; // how far it leans away from the stalk, and how much further it bends on the way out
    float cup, tip, wave; // hollow across, pointed, wavy at the edge
};
static void petal(Mold& m, vec3 o, vec3 ax, vec3 d, const Petal& k, int nu, int nv, vec3 a, vec3 b, float rib = 0) { // a leaf or petal that starts at o. rib: a darker line along its middle
    const vec3 s = norm(cross(ax, d));
    std::vector<vec3> c(nv + 1), n(nv + 1);
    vec3 p = o;
    for (int j = 0; j <= nv; j++) {
        const float t = k.open + k.curl * j / nv;
        c[j] = p;
        n[j] = ax * sinf(t) - d * cosf(t);
        p += (ax * cosf(t) + d * sinf(t)) * (k.L / nv);
    }
    const float e = lerpf(1.5f, .75f, k.tip), f = lerpf(.55f, 1.15f, k.tip), ph = dot(d, V(7, 3, 5));
    net(
        m, nu, nv, false, n[nv / 2],
        [&](float u, float v) {
            const int j = (int)(v * nv + .5f);
            const float x = u * 2 - 1, w = k.W * .5f * powf(tmax(0.0f, sinf(PI * powf(v * .93f + .05f, e))), f);
            return c[j] + s * (x * w) + n[j] * (w * (k.cup * x * x + k.wave * x * sinf(v * 9 + ph + (x > 0 ? 2.1f : 0))));
        },
        [&](float u, float v, vec3, vec3) { return mix(a, b, smooth(0, .9f, v)) * (1 - rib * (1 - fabsf(u * 2 - 1))); });
}
static void sprig(Mold& m, vec3 a, vec3 d, vec3 n, float L, float w, vec3 col) { // the least a leaf can be: two triangles, soft like the bush it is on
    const vec3 s0 = cross(d, n), s = norm(len(s0) > 1e-4f ? s0 : cross(d, V(.3f, .1f, 1))) * w, mid = a + d * (L * .45f) + n * (w * .25f), tip = a + d * L;
    const vec3 p[3] = { a, mid - s, tip }, q[3] = { a, tip, mid + s }, c[3] = { col * .82f, col, col * 1.12f }, e[3] = { col * .78f, col * 1.05f, col * .94f };
    const vec3 np[3] = { n, norm(n - s * (.5f / w)), n }, nq[3] = { n, n, norm(n + s * (.5f / w)) };
    soft(m, p, np, c);
    soft(m, q, nq, e);
}
static std::vector<vec3> stalk(Mold& m, vec3 p, vec3 lean, float H, float r0, float r1, int n, int seg, vec3 col) { // lean: how far over it is at the top
    std::vector<vec3> l;
    std::vector<float> r;
    for (int i = 0; i <= seg; i++) {
        const float t = i / (float)seg;
        l.push_back(p + UP * (H * (t - .02f)) + lean * (t * t));
        r.push_back(lerpf(r0, r1, t));
    }
    hose(m, l, r, n, col, false);
    return l;
}
static vec3 lastWay(const std::vector<vec3>& l) { return norm(l.back() - l[l.size() - 2]); }
// Leaves up a stalk, each a third of a turn or so from the one before
static void leavesUp(Mold& m, const std::vector<vec3>& l, int n, float from, float to, const Petal& k, bool fine, vec3 col, Rng& r) {
    for (int i = 0; i < n; i++) {
        const float t = lerpf(from, to, n > 1 ? i / (n - 1.0f) : 0), g = r(.8f, 1.15f), a = i * GOLD + r(-.3f, .3f);
        Petal q = k;
        q.L *= g * (1.1f - t * .5f), q.W *= g * (1.1f - t * .5f), q.open += r(-.15f, .15f);
        const vec3 c = col * r(.84f, 1.1f);
        petal(m, onLine(l, t), UP, round_(a), q, fine ? 2 : 1, fine ? 4 : 2, c * .78f, c * 1.05f, fine ? .16f : 0);
    }
}
static void leavesLow(Mold& m, vec3 p, int n, const Petal& k, bool fine, vec3 col, Rng& r) { // from the ground up
    for (int i = 0; i < n; i++) {
        const float g = r(.7f, 1.1f), a = i * GOLD + r(-.3f, .3f);
        Petal q = k;
        q.L *= g, q.W *= r(.85f, 1.1f), q.open += r(-.12f, .12f);
        const vec3 c = col * r(.82f, 1.1f);
        petal(m, p - UP * (k.L * .02f), UP, round_(a), q, fine ? 2 : 1, fine ? 5 : 2, c * .72f, c * 1.06f, fine ? .16f : 0);
    }
}

// ---- blossoms
enum { BL_SUN, BL_DAISY, BL_POPPY, BL_ROSE, BL_LILY, BL_IRIS, BL_ORCHID, BL_DAFFODIL, BL_FRILL, BL_STARS, BL_LOTUS, BL_CLOCK, BL_PUFF, BL_HIBISCUS };
struct Dress {
    vec3 a, b, g; // petals, the middle, what is green
    int petals;
    float open;
    bool lit;
    int look; // 0 from afar, 1 one of many, 2 from nearby
};
static void disc(Mold& m, vec3 p, const Axes& f, float R, float h, int n, vec3 a, vec3 b) { // the middle of a daisy: seeds in rings
    net(
        m, n, tmax(2, n / 4), true, f.ax, [&](float u, float v) { return p + f.at(2 * PI * u) * (R * (1 - v)) + f.ax * (h * sqrtf(tmax(0.0f, 1 - (1 - v) * (1 - v)))); },
        [&](float u, float v, vec3, vec3) { return mix(b, a, v) * (.80f + .35f * spot((int)(u * n * 2), (int)(v * 9), 3, 5)); });
}
static void blossom(Mold& m, int what, vec3 p, vec3 dir, float s, const Dress& k, Rng& r) { // s: from its middle to the tips
    const Axes f = axes(dir);
    const float turn = r(0, 6.28f), o = k.open;
    const vec3 A = k.a * r(.88f, 1.08f), B = k.b, G = k.g, WH = V(1, 1, 1);
    const bool fine = k.look > 0;
    const int nu = fine ? 2 : 1, nv = k.look > 1 ? 4 : fine ? 3 : 2, n = fine ? k.petals : tmax(3, tmin(k.petals, 6));
    const float fat = fine ? 1 : tmin(2.6f, k.petals / (float)n);
    const bool was = m.glow;
    m.glow = was || k.lit;
    auto whorl = [&](int c, Petal q, float ring, float at, vec3 a, vec3 b, float rib) {
        for (int i = 0; i < c; i++) {
            const vec3 d = f.at(at + i * 2 * PI / c + r(-.05f, .05f));
            Petal w = q;
            w.L *= r(.93f, 1.05f), w.open += r(-.06f, .06f);
            const float dye = r(.93f, 1.05f);
            petal(m, p + d * ring, f.ax, d, w, nu, nv, a * dye, b * dye, rib);
        }
    };
    switch (what) {
    case BL_SUN: {
        const float w = tmin(.9f, 5.2f / n) * s;
        if (fine) whorl(tmin(12, n), { s * .55f, w * .8f, 1.5f, -.2f, .1f, .9f, 0 }, s * .30f, turn, G * .7f, G, 0);
        whorl(n, { s * .68f, w * (fine ? .62f : 1.0f), 1.55f * o, .15f, .25f, fine ? .85f : .4f, 0 }, s * .31f, turn, A * .88f, A, .10f);
        if (fine) whorl(n, { s * .56f, w * .60f, 1.32f * o, .20f, .25f, .85f, 0 }, s * .38f, turn + PI / n, A * .88f, mix(A, WH, .12f), .10f);
        disc(m, p + f.ax * (s * .02f), f, s * (fine ? .38f : .30f), s * .12f, fine ? 20 : 6, B * .8f, mix(B, A, .5f));
        break;
    }
    case BL_DAISY:
        whorl(n, { s * .84f, tmin(1.0f, 4.6f / k.petals * fat) * s, 1.45f * o, .12f, .2f, .35f, 0 }, s * .16f, turn, A * .9f, A, .06f);
        disc(m, p, f, s * .25f, s * .14f, fine ? 10 : 5, B, B * .8f);
        break;
    case BL_POPPY:
        whorl(tmin(n, 7), { s, s * (n < 6 ? 1.45f : 1.0f) * (fine ? 1 : 1.2f), 1.05f * o, .38f, .38f, .02f, fine ? .20f : 0 }, s * .05f, turn, mix(A, B, fine ? .6f : .08f), fine ? A : A * 1.1f, 0);
        orb(m, p + f.ax * (s * .16f), s * (fine ? .14f : .09f), fine ? 8 : 4, fine ? 5 : 3, [&](vec3 d) { return mix(B, G, .4f + .4f * dot(d, f.ax)); });
        if (k.look > 1)
            for (int i = 0; i < 22; i++) {
                const vec3 d = f.at(i * GOLD), e = p + f.ax * (s * r(.18f, .30f)) + d * (s * r(.22f, .34f));
                hose(m, { p + d * (s * .08f), e }, { s * .008f, s * .022f }, 3, B * r(.7f, 1.1f));
            }
        break;
    case BL_ROSE:
        for (int i = 0; i < n + (fine ? 0 : 1); i++) {
            const float t = (i + .5f) / n, L = s * lerpf(.62f, 1.0f, t);
            const vec3 d = f.at(turn + i * GOLD);
            petal(m, p + d * (s * (.04f + .10f * t)), f.ax, d, { L, L * lerpf(.75f, 1.15f, t) * fat, lerpf(.02f, .98f, powf(t, 1.4f)) * o, lerpf(-.35f, .45f, t), .5f, .1f, fine ? .12f * t : 0 }, nu, nv, A * lerpf(.62f, .84f, t), mix(A, WH, .10f + .10f * t) * r(.92f, 1.04f));
        }
        orb(m, p + f.ax * (s * .22f), s * (fine ? .15f : .45f), fine ? 6 : 5, 4, [&](vec3) { return mix(A, B, .25f) * .7f; });
        if (fine) whorl(5, { s * .55f, s * .22f, 1.5f, .5f, .2f, 1, 0 }, s * .05f, turn, G * .8f, G, 0);
        break;
    case BL_LILY: {
        const int c = tmin(n, 8);
        whorl(c, { s * 1.15f, s * .40f * (6.0f / c), .30f + .42f * o, 1.15f * o, .35f, .85f, fine ? .08f : 0 }, s * .03f, turn, mix(A, B, .55f), A, -.12f);
        if (fine)
            for (int i = 0; i < 6; i++) {
                const vec3 d = f.at(turn + .5f + i * PI / 3), e = p + f.ax * (s * .72f) + d * (s * .26f);
                hose(m, { p, p + f.ax * (s * .4f) + d * (s * .07f), e }, { s * .012f }, 3, mix(G, WH, .4f), false);
                hose(m, { e - d * (s * .05f), e + d * (s * .05f) }, { s * .028f }, 4, V(.48f, .24f, .10f));
            }
        break;
    }
    case BL_IRIS:
        whorl(3, { s * 1.05f, s * .62f, 1.0f, 1.55f * o, .10f, .15f, fine ? .22f : 0 }, s * .05f, turn, mix(A, B, .7f), A, -.10f);
        whorl(3, { s * .95f, s * .60f, .42f * o, -.55f, .55f, .20f, fine ? .22f : 0 }, s * .05f, turn + PI / 3, A * .8f, mix(A, WH, .28f), 0);
        if (fine)
            for (int i = 0; i < 3; i++) { // the beard
                const vec3 d = f.at(turn + i * 2 * PI / 3);
                hose(m, { p + d * (s * .06f) + f.ax * (s * .06f), p + d * (s * .34f) + f.ax * (s * .18f) }, { s * .05f, s * .03f }, 5, B);
            }
        break;
    case BL_ORCHID: {
        const float up = -PI / 2, w = o * 1.35f;
        for (int i = 0; i < 3; i++) petal(m, p, f.ax, f.at(up + i * 2 * PI / 3), { s * .95f, s * .46f, w, .1f, .15f, .55f, 0 }, nu, nv, mix(A, WH, .2f), A * .94f, .10f);
        for (int i = 0; i < 2; i++) petal(m, p + f.ax * (s * .04f), f.ax, f.at(i ? PI + .22f : -.22f), { s, s * 1.05f, w, .15f, .12f, .1f, fine ? .10f : 0 }, nu, nv, mix(A, B, .25f), mix(A, WH, .12f), .06f);
        petal(m, p + f.ax * (s * .10f), f.ax, f.at(PI / 2), { s * .62f, s * .46f, .55f, 1.1f, .6f, .1f, fine ? .25f : 0 }, nu, nv, B * .75f, B, 0);
        if (fine) orb(m, p + f.ax * (s * .14f), s * .10f, 6, 4, [&](vec3) { return mix(B, V(1, .9f, .5f), .6f); });
        break;
    }
    case BL_DAFFODIL: {
        whorl(6, { s, s * .62f, 1.45f * o, .10f, .15f, .6f, 0 }, s * .08f, turn, A * .9f, A, .06f);
        const int c = fine ? 14 : 6;
        for (int in = 0; in < (fine ? 2 : 1); in++)
            net(
                m, c, fine ? 4 : 2, true, BODY, [&](float u, float v) { return p + f.at(2 * PI * u) * (s * ((in ? .20f : .22f) + .06f * v + .16f * v * v * v * (1 + .25f * (((int)(u * c + .5f) & 1) ? 1 : -1)))) + f.ax * (s * .72f * v); },
                [&](float, float v, vec3, vec3) { return mix(B * (in ? .5f : .82f), B, v); });
        break;
    }
    case BL_FRILL:
        whorl(tmin(n, 14), { s, s * .52f, 1.15f * o, .2f, .5f, .02f, fine ? .75f : 0 }, s * .10f, turn, A * .7f, A, 0);
        whorl(fine ? 9 : 3, { s * .55f, s * .16f, .55f, .3f, .2f, 1, 0 }, s * .05f, turn, B, mix(A, B, .5f), 0);
        orb(m, p - f.ax * (s * .16f), s * .22f, fine ? 8 : 4, fine ? 5 : 3, [&](vec3 d) { return G * (.7f + .2f * d.y); });
        break;
    case BL_STARS: { // many small ones on a ball. More petals: closer together
        const int c = k.look > 1 ? 40 + k.petals * 5 : fine ? 26 + k.petals * 2 : 9;
        orb(m, p, s * (fine ? .76f : .88f), fine ? 9 : 5, fine ? 6 : 4, [&](vec3 d) { return mix(A, G, .15f) * (.72f + .15f * d.y); });
        const float w = s * 2.7f / sqrtf((float)c);
        for (int i = 0; i < c; i++) {
            const float y = 1 - 2 * (i + .5f) / c, e = sqrtf(tmax(0.0f, 1 - y * y));
            const vec3 d = norm(f.ax * y + f.at(i * GOLD) * e + r.dir() * .12f), q = p + d * (s * r(.86f, 1.0f)), c0 = mix(A, B, r(0, .35f)) * r(.86f, 1.08f);
            const Axes l = axes(d);
            const float t = r(0, 1.5f);
            for (int j = 0; j < 4; j++) {
                const vec3 e0 = l.at(t + j * PI / 2), e1 = l.at(t + (j + 1) * PI / 2), tip = q + norm(e0 + e1) * w * .62f + d * (w * .10f);
                const vec3 tp[3] = { q, q + e0 * (w * .42f), tip }, tq[3] = { q, tip, q + e1 * (w * .42f) }, nn[3] = { d, norm(d + e0 * .3f), norm(d + e0 * .3f + e1 * .3f) }, col[3] = { c0 * .72f, c0, mix(c0, WH, .10f) };
                soft(m, tp, nn, col);
                if (fine) soft(m, tq, nn, col);
            }
        }
        break;
    }
    case BL_LOTUS: {
        const int rows = fine ? 3 : 1, each = fine ? tmax(4, n / 3) : 5;
        for (int j = rows - 1; j >= 0; j--) {
            const float t = rows > 1 ? j / (rows - 1.0f) : .7f;
            whorl(each, { s * lerpf(.78f, 1.02f, t), s * tmin(.72f, 3.2f / each) * (fine ? 1 : 1.2f), lerpf(.30f, 1.20f, t) * o, .12f - .45f * t, .5f, .75f, 0 }, s * .10f, turn + j * PI / each, mix(A, WH, .45f), A, .05f);
        }
        orb(m, p + f.ax * (s * .12f), s * .15f, fine ? 9 : 4, fine ? 5 : 3, [&](vec3 d) { return B * (.75f + .25f * dot(d, f.ax)); });
        if (k.look > 1)
            for (int i = 0; i < 26; i++) {
                const vec3 d = f.at(i * GOLD);
                hose(m, { p + d * (s * .10f), p + d * (s * r(.20f, .28f)) + f.ax * (s * r(.18f, .30f)) }, { s * .015f, s * .010f }, 3, B * r(.85f, 1.1f), false);
            }
        break;
    }
    case BL_CLOCK: { // ready to be blown away
        orb(m, p, s * .13f, fine ? 6 : 4, 4, [&](vec3) { return B * .6f; });
        const int c = k.look > 1 ? 110 : fine ? 60 : 16;
        for (int i = 0; i < c; i++) {
            const float y = 1 - 1.9f * (i + .5f) / c, e = sqrtf(tmax(0.0f, 1 - y * y));
            const vec3 d = norm(f.ax * y + f.at(i * GOLD) * e), q = p + d * (s * .82f);
            const Axes l = axes(d);
            if (fine) hose(m, { p + d * (s * .10f), q }, { s * .006f }, 3, mix(A, G, .2f), false);
            const int arms = fine ? 5 : 3;
            for (int j = 0; j < arms; j++) {
                const vec3 e0 = l.at(j * 2 * PI / arms), w = cross(d, e0) * (s * (fine ? .016f : .09f));
                m.tri(q - w, q + w, q + e0 * (s * (fine ? .17f : .34f)) + d * (s * .15f), A * r(.88f, 1), d);
            }
        }
        break;
    }
    case BL_PUFF: {
        const int c = k.look > 1 ? 46 + k.petals * 3 : fine ? 40 : 10;
        for (int i = 0; i < c; i++) {
            const float e = sqrtf((i + .5f) / c), a = i * GOLD;
            const vec3 d = f.at(a), at = norm(f.ax * lerpf(1, .25f, e * o) + d * (e * 1.3f * o)), w = cross(at, f.at(a + PI / 2)) , sd = norm(cross(at, w)) * (s * (fine ? .05f : .17f)), tip = p + at * (s * r(.85f, 1.05f));
            const vec3 tp[3] = { p + d * (s * .12f * e) - sd * .6f, p + d * (s * .12f * e) + sd * .6f, tip + sd }, tq[3] = { tp[0], tp[2], tip - sd }, nn[3] = { at, at, norm(at + f.ax) }, col[3] = { B * .8f, B * .8f, A * r(.9f, 1.08f) };
            const vec3 cq[3] = { col[0], col[2], col[2] };
            soft(m, tp, nn, col);
            soft(m, tq, nn, cq);
        }
        break;
    }
    default: { // hibiscus
        whorl(5, { s, s * .92f, 1.0f * o, .45f, .20f, .05f, fine ? .20f : 0 }, s * .04f, turn, mix(A, B, .65f), A, .07f);
        const vec3 e = p + f.ax * (s * .85f) + f.y * (s * .10f);
        hose(m, { p, p + f.ax * (s * .45f), e }, { s * .035f, s * .028f, s * .022f }, fine ? 5 : 3, mix(A, WH, .4f));
        for (int i = 0; i < (k.look > 1 ? 16 : fine ? 7 : 0); i++) orb(m, mix(p, e, .55f + .45f * i / 16.0f) + f.at(i * GOLD) * (s * .07f), s * .026f, 4, 3, [&](vec3) { return V(.98f, .82f, .30f); });
    }
    }
    m.glow = was;
}

// ---- whole plants
static const char* const FLOWERS[] = { "sunflower", "daisy", "poppy", "rose", "lily", "iris", "orchid", "daffodil", "cornflower", "allium", "dandelion", "thistle", "foxglove", "lupin", "snowdrop", "bird of paradise", "water lily", "lotus", "pitcher plant", "flytrap", "moonflower" };
enum { FW_SUN, FW_DAISY, FW_POPPY, FW_ROSE, FW_LILY, FW_IRIS, FW_ORCHID, FW_DAFFODIL, FW_CORN, FW_ALLIUM, FW_DANDELION, FW_THISTLE, FW_FOXGLOVE, FW_LUPIN, FW_SNOWDROP, FW_BIRD, FW_WATER, FW_LOTUS, FW_PITCHER, FW_TRAP, FW_MOON };
enum { FO_WHAT, FO_TALL, FO_MANY, FO_DIFFER, FO_PATCH, FO_HEAD, FO_PETALS, FO_OPEN, FO_LEAVES, FO_BENT, FO_GLOW };
static const Knob FLOWER[] = {
    { "what", 0, 20, 1, 0, FLOWERS },
    { "height, m", .05f, 8, .01f, 0, 0 },
    { "how many", 1, 60, 1, 0, 0 },
    { "heights differ", 0, 1, .01f, 0, 0 },
    { "patch width, m", 0, 6, .01f, 0, 0 },
    { "flower size, m", .01f, 1.5f, .005f, "flowers", 0 },
    { "petals", 3, 40, 1, 0, 0 },
    { "opened", .1f, 1.3f, .01f, 0, 0 },
    { "leaves", 0, 2, .01f, "looks", 0 },
    { "bent", 0, 1, .01f, 0, 0 },
    { "glows", 0, 1, 1, 0, NOYES },
};
static void bellAt(Mold& m, vec3 p, vec3 d, float L, int n, vec3 a, vec3 in) { // a foxglove's
    turned(m, p, d, { { 0, L * .10f, a * .8f }, { L * .28f, L * .20f, a }, { L * .75f, L * .27f, a * 1.05f }, { L, L * .40f, mix(a, V(1, 1, 1), .25f) }, { L * .84f, L * .26f, in }, { L * .60f, 0, in * .6f } }, n);
}
static void padAt(Mold& m, vec3 c, float R, float turn, float dish, bool fine, vec3 a, vec3 b) { // a leaf that lies on the water, with its notch
    const float gap = .16f;
    net(
        m, fine ? 22 : 9, fine ? 3 : 1, false, UP,
        [&](float u, float v) {
            const float w = turn + lerpf(gap, 2 * PI - gap, u);
            return c + round_(w) * (R * (.02f + .98f * v)) + UP * (R * dish * v * v * (1 + .25f * sinf(w * 5)));
        },
        [&](float u, float v, vec3, vec3) { return mix(b, a, v) * (.86f + .14f * fabsf(sinf(u * 22 * PI * .5f))) * (v > .95f ? .88f : 1); });
}
static void flower(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    const int what = (int)v[FO_WHAT], all = (int)v[FO_MANY], petals = (int)v[FO_PETALS], step = fine || all < 7 ? 1 : all < 24 ? 2 : all < 32 ? 3 : 4;
    const float S = v[FO_HEAD] * .5f, full = v[FO_LEAVES], bent = v[FO_BENT];
    const vec3 A = q.c[0], B = q.c[1], G = q.c[2], WH = V(1, 1, 1);
    const bool lit = v[FO_GLOW] > .5f;
    const vec3 SUNNY = V(.42f, .55f, .72f); // where all the sunflowers look
    for (int i = 0; i < all; i++) {
        if (i % step) continue;
        Rng r(q.seed + i * 131, 71);
        const float a = i * GOLD + q.seed % 6 + r(-.4f, .4f), e = all > 1 ? sqrtf((i + .3f) / all) : 0, H = v[FO_TALL] * (1 - v[FO_DIFFER] * .7f * (i ? r() : 0)), hs = S * r(.82f, 1.1f) * (step > 3 ? 1.55f : step > 1 ? 1.25f : 1);
        const vec3 p = round_(a) * (v[FO_PATCH] * .5f * e), lean = round_(a + r(-.9f, .9f)) * (H * (.04f + .45f * bent * r(.3f, 1))), g = G * r(.84f, 1.1f);
        const Dress k = { A, B, g, petals, v[FO_OPEN] * r(.88f, 1.05f), lit, fine ? (all < 10 ? 2 : 1) : 0 };
        const int n = fine ? 5 : 3, seg = fine ? 6 : 3;
        const float fat = fine ? 1.0f : 1.6f;
        auto count = [&](float c) { return (int)(c * full * (fine ? 1 : .5f) + .5f); };
        auto stem = [&](float thick) { return stalk(m, p, lean, H, H * thick * fat, H * thick * .6f * fat, n, seg, g * .82f); };
        switch (what) {
        case FW_SUN: {
            const auto l = stem(.010f);
            leavesUp(m, l, count(8), .22f, .86f, { H * .17f, H * .13f, 1.0f, .75f, .18f, .45f, .05f }, fine, g, r);
            const vec3 d = norm(SUNNY + r.dir() * .22f);
            hose(m, { l.back(), l.back() + UP * (hs * .10f) + d * (hs * .16f) }, { H * .008f * fat }, n, g * .8f);
            blossom(m, BL_SUN, l.back() + UP * (hs * .10f) + d * (hs * .16f), d, hs, k, r);
            break;
        }
        case FW_DAISY: {
            const auto l = stem(.008f);
            leavesUp(m, l, count(3), .08f, .45f, { H * .22f, H * .05f, .8f, .5f, .2f, .7f, .3f }, fine, g, r);
            blossom(m, BL_DAISY, l.back(), norm(lastWay(l) + SUNNY * .5f), hs, k, r);
            break;
        }
        case FW_POPPY: {
            leavesLow(m, p, count(5), { H * .34f, H * .07f, .55f, .9f, .2f, .8f, .7f }, fine, g, r);
            if (i % 5 == 3) { // not open yet: it hangs its head
                const vec3 t = p + lean + UP * (H * .86f), d = round_(a);
                hose(m, { p - UP * (H * .02f), p + UP * (H * .5f) + lean * .3f, t, t + d * (H * .05f) + UP * (H * .03f), t + d * (H * .09f) - UP * (H * .02f) }, { H * .006f * fat }, n, g * .85f, false);
                pillow(m, t + d * (H * .095f) - UP * (H * .02f + hs * .30f), V(hs * .22f, 0, 0), V(0, hs * .34f, 0), V(0, 0, hs * .22f), 1, fine ? 8 : 4, fine ? 6 : 3, g);
                break;
            }
            const auto l = stem(.006f);
            blossom(m, BL_POPPY, l.back(), norm(lastWay(l) + SUNNY * .35f + r.dir() * .2f), hs, k, r);
            break;
        }
        case FW_ROSE: {
            const auto l = stem(.010f);
            leavesUp(m, l, count(7), .16f, .85f, { H * .16f, H * .09f, 1.0f, .5f, .15f, .5f, .1f }, fine, g, r);
            for (int j = 0; j < (fine ? 9 : 0); j++) { // thorns
                const vec3 t = onLine(l, .1f + j * .085f), d = round_(j * 2.1f);
                m.tri(t + UP * (H * .012f), t - UP * (H * .008f), t + d * (H * .030f) - UP * (H * .004f), g * .6f, UP + d);
            }
            blossom(m, BL_ROSE, l.back(), norm(lastWay(l) + SUNNY * .3f), hs, k, r);
            break;
        }
        case FW_LILY: {
            const auto l = stem(.009f);
            leavesUp(m, l, count(14), .08f, .80f, { H * .20f, H * .035f, .8f, .8f, .25f, .8f, 0 }, fine, g, r);
            for (int j = 0; j < 3; j++) {
                const vec3 d = norm(round_(a + 1 + j * 2.2f) + UP * (j ? .35f : .9f)), t = l.back() - UP * (H * .05f * j) + d * (hs * .55f);
                hose(m, { l.back() - UP * (H * .05f * j), t }, { H * .005f * fat }, n, g * .85f, false);
                if (j == 2 && i % 2) pillow(m, t + d * (hs * .4f), axes(d).x * (hs * .16f), d * (hs * .5f), axes(d).y * (hs * .16f), 1, fine ? 7 : 4, fine ? 5 : 3, mix(A, g, .5f));
                else blossom(m, BL_LILY, t, d, hs, k, r);
            }
            break;
        }
        case FW_IRIS: {
            leavesLow(m, p, count(7), { H * .95f, H * .06f, .14f, .32f, .35f, .85f, 0 }, fine, mix(g, V(.5f, .62f, .60f), .3f), r);
            const auto l = stem(.009f);
            blossom(m, BL_IRIS, l.back(), norm(UP + lean * (.3f / H)), hs, k, r);
            break;
        }
        case FW_ORCHID: {
            leavesLow(m, p, count(5), { H * .42f, H * .14f, .75f, 1.0f, .25f, .35f, 0 }, fine, g, r);
            const vec3 d = round_(a + r(-.3f, .3f));
            const std::vector<vec3> l = { p - UP * (H * .02f), p + UP * (H * .48f) + d * (H * .02f), p + UP * (H * .86f) + d * (H * (.10f + .10f * bent)), p + UP * H + d * (H * (.32f + .2f * bent)), p + UP * (H * (.92f - .25f * bent)) + d * (H * (.62f + .15f * bent)) };
            worm(m, l, { H * .009f * fat, H * .008f * fat, H * .006f * fat, H * .004f * fat }, n, fine ? 14 : 5, mix(g, V(.35f, .22f, .20f), .35f));
            const int c = fine ? 8 : 4;
            for (int j = 0; j < c; j++) {
                const float t = .52f + .46f * (j + .5f) / c;
                const vec3 at = onLine(l, t), s = V(-d.z, 0, d.x) * (j & 1 ? 1.0f : -1.0f), look = norm(s * .75f + d * .6f + UP * .05f), b = at + look * (hs * .5f) - UP * (hs * .15f);
                hose(m, { at, b }, { H * .003f * fat }, 3, g, false);
                if (j == c - 1) orb(m, b, hs * .28f, fine ? 7 : 4, fine ? 5 : 3, [&](vec3) { return mix(A, g, .5f); });
                else blossom(m, BL_ORCHID, b, look, hs * (1.05f - .3f * j / c), k, r);
            }
            break;
        }
        case FW_DAFFODIL: {
            leavesLow(m, p, count(5), { H * .85f, H * .045f, .12f, .45f, .3f, .4f, 0 }, fine, mix(g, V(.42f, .62f, .55f), .25f), r);
            const auto l = stem(.009f);
            const vec3 d = norm(SUNNY + round_(a) * .4f - UP * .45f), t = l.back() + UP * (hs * .25f) + d * (hs * .35f);
            hose(m, { l.back(), l.back() + UP * (hs * .22f) + d * (hs * .10f), t }, { H * .006f * fat }, n, g, false);
            blossom(m, BL_DAFFODIL, t, d, hs, k, r);
            break;
        }
        case FW_CORN: {
            const auto l = stem(.006f);
            leavesUp(m, l, count(6), .06f, .7f, { H * .24f, H * .022f, .55f, .5f, .2f, .9f, 0 }, fine, mix(g, V(.55f, .62f, .55f), .3f), r);
            blossom(m, BL_FRILL, l.back(), norm(lastWay(l) + SUNNY * .3f), hs, k, r);
            break;
        }
        case FW_ALLIUM: {
            leavesLow(m, p, count(5), { H * .45f, H * .045f, .45f, 1.2f, .3f, .6f, 0 }, fine, g, r);
            const auto l = stem(.007f);
            blossom(m, BL_STARS, l.back() + UP * (hs * .7f), UP, hs, k, r);
            break;
        }
        case FW_DANDELION: {
            leavesLow(m, p, count(9), { H * .70f, H * .16f, 1.15f, .35f, .15f, .35f, .55f }, fine, g, r);
            const auto l = stem(.012f);
            Dress c = k;
            if (i % 5 > 2) {
                c.a = V(.96f, .96f, .94f), c.b = V(.45f, .36f, .26f);
                blossom(m, BL_CLOCK, l.back() + UP * (hs * .3f), UP, hs * 1.15f, c, r);
            } else {
                orb(m, l.back(), hs * .26f, fine ? 6 : 4, 4, [&](vec3) { return g * .8f; });
                blossom(m, BL_PUFF, l.back() + UP * (hs * .1f), norm(lastWay(l) + r.dir() * .1f), hs, c, r);
            }
            break;
        }
        case FW_THISTLE: {
            const auto l = stem(.010f);
            const vec3 pale = mix(g, V(.62f, .70f, .66f), .3f);
            leavesUp(m, l, count(9), .04f, .85f, { H * .28f, H * .085f, .85f, .55f, .25f, .75f, .95f }, fine, pale, r);
            for (int j = 0; j < (all < 5 || fine ? 3 : 1); j++) {
                const vec3 d = j ? norm(round_(a + j * 2.4f) * .8f + UP) : UP, b = j ? onLine(l, .74f - j * .10f) : l.back(), t = j ? b + d * (H * .20f) : b;
                if (j) hose(m, { b, t }, { H * .005f * fat }, n, g * .85f, false);
                const float s = hs * (j ? .75f : 1);
                orb(m, t + d * (s * .25f), s * .42f, fine ? 9 : 5, fine ? 6 : 4, [&](vec3 w) { return pale * (.7f + .2f * w.y); });
                for (int c = 0; c < (fine ? 42 : 0); c++) { // spines
                    const float y = 1 - 1.7f * (c + .5f) / 42;
                    const vec3 w = V(cosf(c * GOLD) * sqrtf(1 - y * y), y, sinf(c * GOLD) * sqrtf(1 - y * y)), o = t + d * (s * .25f) + w * (s * .40f), z = axes(w).x * (s * .035f);
                    m.tri(o - z, o + z, o + w * (s * .22f) + UP * (s * .05f), mix(pale, WH, .25f), w);
                }
                blossom(m, BL_PUFF, t + d * (s * .52f), d, s * .8f, k, r);
            }
            break;
        }
        case FW_FOXGLOVE: {
            leavesLow(m, p, count(7), { H * .26f, H * .11f, .95f, .55f, .15f, .5f, .12f }, fine, g, r);
            const auto l = stem(.006f);
            const int c = fine ? tmax(12, 30 - all) : 7;
            const float side = a + r(-.6f, .6f);
            for (int j = 0; j < c; j++) {
                const float t = .40f + .58f * j / c, big = hs * lerpf(1.1f, .45f, powf(j / (float)c, 1.6f)) * (fine ? 1 : 1.5f);
                const vec3 d = norm(round_(side + sinf(j * 2.4f) * 1.35f) - UP * lerpf(.75f, .15f, j / (float)c)), b = onLine(l, t);
                if (j > c * 4 / 5) pillow(m, b + d * (big * .4f), axes(d).x * (big * .16f), d * (big * .42f), axes(d).y * (big * .16f), 1, fine ? 5 : 3, 3, mix(A, g, .55f));
                else bellAt(m, b, d, big * 1.35f, fine ? 7 : 3, A * r(.88f, 1.08f), mix(B, A, .25f));
            }
            break;
        }
        case FW_LUPIN: {
            const auto l = stem(.007f);
            const int fans = count(6);
            for (int j = 0; j < fans; j++) { // hands of small leaves
                const vec3 b = onLine(l, .06f + .36f * j / tmax(1, fans)), t = b + norm(round_(j * GOLD + a) + UP * .8f) * (H * .19f);
                hose(m, { b, t }, { H * .004f * fat }, 3, g * .85f, false);
                for (int w = 0; w < (fine ? 7 : 4); w++) petal(m, t, UP, round_(w * 2 * PI / (fine ? 7 : 4)), { H * .11f, H * .032f, 1.15f, .3f, .3f, .6f, 0 }, fine ? 2 : 1, 2, g * .8f, g * 1.05f, .1f);
            }
            const int c = fine ? tmax(30, 90 - all * 3) : 16;
            for (int j = 0; j < c; j++) {
                const float t = j / (float)c, w = hs * lerpf(1, .28f, powf(t, 1.3f)) * (fine ? 1 : 1.3f);
                const vec3 b = onLine(l, .42f + .57f * t), d = norm(round_(j * GOLD) + UP * lerpf(.1f, .9f, t)), c0 = mix(A, B, smooth(.25f, 1, t + r(-.1f, .1f)));
                petal(m, b, UP, norm(V(d.x, 0, d.z)), { w, w * .75f, 1.25f - .7f * t, -.9f, .7f, .1f, 0 }, 1, fine ? 3 : 2, mix(c0, B, .3f) * .85f, c0);
                if (fine) petal(m, b + UP * (w * .10f), UP, norm(V(d.x, 0, d.z)), { w * .75f, w * .8f, .55f - .3f * t, .5f, .5f, .1f, 0 }, 1, 2, c0 * .8f, mix(c0, WH, .25f));
            }
            break;
        }
        case FW_SNOWDROP: {
            leavesLow(m, p, count(3), { H * .72f, H * .055f, .15f, .5f, .3f, .3f, 0 }, fine, mix(g, V(.5f, .62f, .58f), .3f), r);
            const vec3 d = round_(a + r(-1, 1)), t = p + UP * (H * .98f) + d * (H * .12f);
            hose(m, { p - UP * (H * .02f), p + UP * (H * .55f), p + UP * (H * .92f) + d * (H * .03f), t, t + d * (H * .06f) - UP * (H * .06f) }, { H * .010f * fat }, n, g, false);
            const vec3 b = t + d * (H * .06f) - UP * (H * .06f);
            orb(m, b - UP * (hs * .10f), hs * .20f, fine ? 6 : 4, 4, [&](vec3) { return g; });
            for (int j = 0; j < 3; j++) petal(m, b - UP * (hs * .15f), -UP, round_(a + j * 2 * PI / 3), { hs * 1.7f, hs * .85f, .22f + .35f * v[FO_OPEN], -.25f, .45f, .4f, 0 }, fine ? 2 : 1, fine ? 4 : 2, A, A * .96f);
            for (int j = 0; j < (fine ? 3 : 0); j++) petal(m, b - UP * (hs * .15f), -UP, round_(a + 1 + j * 2 * PI / 3), { hs * .85f, hs * .5f, .15f, -.05f, .5f, .1f, 0 }, 2, 3, A, B);
            break;
        }
        case FW_BIRD: {
            const int fans = tmax(1, count(4));
            for (int j = 0; j < fans; j++) { // paddles on long stalks
                const vec3 d = round_(a + j * 1.7f), t = p + UP * (H * r(.36f, .58f)) + d * (H * r(.12f, .26f));
                hose(m, { p, p + UP * (H * .35f) + d * (H * .04f), t }, { H * .010f, H * .008f, H * .006f }, n, g * .8f, false);
                petal(m, t, norm(UP + d * .35f), d, { H * .42f, H * .19f, .15f, .65f, .30f, .45f, .06f }, fine ? 4 : 1, fine ? 8 : 2, g * .8f, g * 1.05f, .22f);
            }
            const vec3 d = round_(a + .9f), t = p + UP * H + d * (H * .10f), s = V(-d.z, 0, d.x);
            hose(m, { p, p + UP * (H * .6f) + d * (H * .02f), t }, { H * .012f, H * .009f }, n, g * .85f, false);
            hose(m, { t - d * (hs * .12f), t + d * (hs * .55f) + UP * (hs * .10f), t + d * (hs * 1.35f) + UP * (hs * .22f) }, { hs * .10f, hs * .11f, hs * .008f }, fine ? 7 : 4, mix(g, V(.70f, .30f, .34f), .45f));
            m.glow = lit;
            for (int j = 0; j < 5; j++) petal(m, t + d * (hs * (.10f + .12f * j)) + UP * (hs * .10f), UP, norm(d * (j - 1.2f) + s * ((j & 1) ? .35f : -.35f)), { hs * r(.95f, 1.2f), hs * .24f, .10f + .13f * fabsf(j - 1.5f), .15f, .4f, .95f, 0 }, fine ? 2 : 1, fine ? 5 : 2, A * .85f, A, .1f);
            for (int j = 0; j < 2; j++) petal(m, t + d * (hs * (.30f + .22f * j)) + UP * (hs * .12f), norm(UP * .75f + d), d, { hs * .8f, hs * .12f, -.15f, .2f, .5f, 1, 0 }, fine ? 2 : 1, fine ? 3 : 2, B, B * 1.1f);
            m.glow = false;
            break;
        }
        case FW_WATER: {
            const vec3 c = p * 1.0f + UP * (H * .02f * (i % 5));
            const float R = hs * r(1.15f, 2.1f);
            if (r() < full) padAt(m, c, R, r(0, 6.28f), .035f, fine, g, mix(g, V(.50f, .24f, .22f), r(0, .45f)));
            if (i % 3 == 0) blossom(m, BL_LOTUS, c + round_(r(0, 6.28f)) * (R * .95f) + UP * (H * .30f), norm(UP + r.dir() * .2f), hs, k, r);
            break;
        }
        case FW_LOTUS: {
            const vec3 t = p + lean + UP * H;
            stalk(m, p, lean, H, H * .008f * fat, H * .006f * fat, n, fine ? 4 : 2, g * .75f);
            if (i % 3 == 0) {
                if (i % 2 && all > 5) { // only the pod is left, with holes for its seeds
                    turned(m, t, UP, { { 0, hs * .05f, g * .7f }, { hs * .55f, hs * .40f, mix(g, B, .4f) }, { hs * .62f, hs * .36f, mix(g, B, .4f) }, { hs * .58f, 0, B * .7f } }, fine ? 12 : 5);
                    for (int j = 0; j < (fine ? 8 : 0); j++) orb(m, t + UP * (hs * .60f) + round_(j * GOLD) * (hs * .11f * sqrtf((float)j)), hs * .045f, 5, 3, [&](vec3) { return V(.25f, .20f, .12f); });
                } else blossom(m, BL_LOTUS, t, norm(UP + r.dir() * .2f), hs, k, r);
            } else if (r() < full) padAt(m, t - UP * (H * r(.1f, .4f)), hs * r(1.4f, 2.0f), r(0, 6.28f), .20f, fine, g, mix(g, WH, .15f));
            break;
        }
        case FW_PITCHER: {
            const float w = H * .5f * tmin(1.0f, .35f + S * 3);
            const vec3 d = round_(a), lip = p + d * (H * .24f) + UP * (H * .80f), c0 = mix(g, A, r(.1f, .6f));
            worm(
                m, { p, p + d * (H * .20f) + UP * (H * .10f), p + d * (H * .27f) + UP * (H * .42f), lip }, { w * .10f, w * .16f, w * .34f, w * .30f, w * .22f }, fine ? 12 : 5, fine ? 12 : 4, [&](float t, float u, vec3, vec3) { return mix(c0, A, clampf(smooth(.3f, 1, t) * .6f + .30f * sinf(u * 7 + t * 5), 0, 1)); });
            const vec3 up = norm(UP + d * .15f);
            turned(m, lip, up, { { 0, w * .20f, A }, { w * .02f, w * .31f, mix(A, B, .5f) }, { w * .06f, w * .27f, B }, { w * .0f, w * .19f, A * .5f }, { -w * .5f, w * .12f, A * .22f }, { -w * .5f, 0, A * .15f } }, fine ? 14 : 6);
            petal(m, lip - d * (w * .22f), norm(UP + d * .2f), d, { w * .95f, w * .75f, .25f, 1.15f, .25f, .15f, .15f }, fine ? 4 : 1, fine ? 5 : 2, c0, A, -.10f);
            break;
        }
        case FW_TRAP: {
            const vec3 d = round_(a), b = p + d * (H * (.25f + .30f * e)) + UP * (H * r(.35f, 1) * .7f), red = mix(A, g, .1f);
            petal(m, p, UP, d, { len(b - p), H * .20f, atan2f(len(V(b.x - p.x, 0, b.z - p.z)), b.y - p.y), 0, .3f, .1f, 0 }, fine ? 2 : 1, fine ? 4 : 2, g * .8f, g, .12f);
            const vec3 s = V(-d.z, 0, d.x), up = norm(d + UP * .9f);
            for (int two = 0; two < 2; two++) {
                const vec3 o = s * (two ? 1.0f : -1.0f), mid = b;
                const float w = tmax(.02f, v[FO_HEAD]) * r(.8f, 1.1f), gape = .30f + .45f * v[FO_OPEN];
                auto P = [&](float u, float t) {
                    const float x = (u - .5f) * PI * .94f, h = t * cosf(x) * w * .62f;
                    return mid + up * (w * .5f * (1 + sinf(x))) + o * (h * sinf(gape * (.55f + .75f * t))) + cross(up, s) * ((dot(cross(up, s), UP) > 0 ? 1.0f : -1.0f) * h * cosf(gape * (.55f + .75f * t)));
                };
                net(m, fine ? 8 : 3, fine ? 4 : 1, false, UP - o, P, [&](float, float t, vec3, vec3) { return mix(red, mix(red, g, .7f), smooth(.75f, 1, t)); });
                for (int j = 1; j < (fine ? 12 : 0); j++) { // its teeth
                    const vec3 t0 = P((j - .22f) / 12, 1), t1 = P((j + .22f) / 12, 1), tip = P(j / 12.0f, 1) * 2 - P(j / 12.0f, .62f);
                    m.tri(t0, t1, tip - o * (w * .10f), g * 1.15f, UP);
                }
            }
            break;
        }
        default: { // moonflower: from another world
            const auto l = stem(.012f);
            leavesUp(m, l, count(6), .08f, .72f, { H * .26f, H * .06f, .9f, 1.3f, .4f, .9f, .1f }, fine, g, r);
            const vec3 d = norm(lastWay(l) * .6f + lean * (1.2f / H) + UP * .3f);
            blossom(m, BL_LOTUS, l.back(), d, hs, k, r);
            for (int j = 0; j < (fine ? 7 : 3); j++) { // drops of light on threads
                const vec3 w = axes(d).at(j * 2 * PI / (fine ? 7 : 3)), t = l.back() + d * (hs * r(.8f, 1.25f)) + w * (hs * r(.35f, .6f));
                hose(m, { l.back(), l.back() + d * (hs * .7f) + w * (hs * .1f), t }, { hs * .012f }, 3, g * 1.2f, false);
                m.glow = lit;
                orb(m, t, hs * .055f * fat, fine ? 7 : 4, fine ? 5 : 3, [&](vec3) { return B; });
                m.glow = false;
            }
        }
        }
    }
    if (m.v.empty()) stalk(m, V(0, 0, 0), V(0, 0, 0), v[FO_TALL], .01f, .005f, 3, 2, G); // no leaves asked for, and no flower fell on this one
}
