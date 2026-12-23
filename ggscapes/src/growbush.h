// growbush.h - bushes, hedges, climbers, cacti, and what lies on the ground of a wood or stands in a garden. Included by growdeep.h
// after growflora.h, whose petals and blossoms it uses. Bushes and cacti are made one meter high and then as big as asked for.
#pragma once

// ---- tools
struct Lobe {
    vec3 c;
    float r;
};
static std::vector<Lobe> dome(int n, float W, Rng& r) { // a bush: balls side by side, one high and W wide
    std::vector<Lobe> o;
    for (int i = 0; i < n; i++) {
        const float e = n > 1 ? sqrtf(i / (n - 1.0f)) : 0, k = tmin(.46f, W * .5f) * lerpf(1, .62f, e) * r(.88f, 1.08f), a = i * GOLD + r(-.3f, .3f);
        const Lobe b = { round_(a) * (tmax(0.0f, W * .5f - k) * e) + UP * (k * .75f + tmax(0.0f, 1 - k * 1.75f) * (1 - e * e) * r(.85f, 1)), k };
        o.push_back(b);
    }
    return o;
}
static bool onSkin(const std::vector<Lobe>& b, Rng& r, float deep, vec3& p, vec3& d) { // somewhere on the outside of them
    float all = 0;
    for (const Lobe& k : b) all += k.r * k.r;
    float at = r() * all;
    size_t w = 0;
    while (w + 1 < b.size() && (at -= b[w].r * b[w].r) > 0) w++;
    d = r.dir();
    if (d.y < -.75f) d.y = -d.y;
    p = b[w].c + d * (b[w].r * deep);
    for (size_t i = 0; i < b.size(); i++)
        if (i != w && len(p - b[i].c) < b[i].r * .80f) return false;
    return p.y > .015f;
}
static void foliage(Mold& m, const std::vector<Lobe>& b, int n, float L, vec3 a, vec3 a2, bool fine, Rng& r) {
    const int skip = fine || b.size() < 20 ? 1 : 3;
    for (size_t i = 0; i < b.size(); i += skip) orb(m, b[i].c, b[i].r * (skip > 1 ? 1.0f : .76f), fine ? 9 : 5, fine ? 6 : 4, [&](vec3 d) { return a * (.42f + .16f * d.y); });
    const float big = fine ? 1.25f : 2.6f;
    for (int i = 0, tries = 0; i < n && tries < n * 6; tries++) {
        vec3 p, d;
        if (!onSkin(b, r, r(.82f, .99f), p, d)) continue;
        i++;
        const vec3 nn = norm(d + UP * .35f), way = norm(d * .55f + r.dir() * .9f);
        sprig(m, p, way, nn, L * big * r(.7f, 1.2f), L * .27f * big, mix(a, a2, r()) * (.64f + .42f * clampf(p.y, 0, 1)) * r(.92f, 1.06f));
    }
}
static void sized(const Mold& in, Mold& out, float k) {
    for (Vtx t : in.v) {
        for (float& x : t.p) x *= k;
        out.v.push_back(t);
    }
}
static vec3 barkAt(vec3 c, float t, float a, u32 seed) { return c * (.62f + .55f * noise(V(cosf(a) * 2.2f, t * 7, sinf(a) * 2.2f) + V(20, 20, 20), seed)); }
static void trunkOf(Mold& m, const std::vector<vec3>& l, const std::vector<float>& rr, bool fine, vec3 c, u32 seed) {
    worm(m, l, rr, fine ? 9 : 5, fine ? 12 : 4, [&](float t, float a, vec3, vec3) { return barkAt(c, t, a, seed); });
}
static void splitLeaf(Mold& m, vec3 o, vec3 way, vec3 nn, float L, float W, int fingers, bool fine, vec3 col) { // a monstera's
    const vec3 s = norm(cross(way, nn));
    for (int g = -1; g <= 1; g += 2)
        for (int i = 0; i < fingers; i++) {
            const float t = (i + .5f) / fingers, hw = L * .56f / fingers, k = W * .60f * powf(sinf(PI * clampf(t * .80f + .17f, 0, 1)), .7f);
            const vec3 mid = o + way * (L * (t * .92f)) - nn * (L * .22f * t * t), d = norm(s * (float)g + way * lerpf(-.55f, 1.15f, t)), a = mid - way * hw, b = mid + way * hw, e = mid + d * k - nn * (k * .20f), q = mid + d * (k * .66f) + nn * (k * .06f);
            const vec3 c = col * (.86f + .10f * (i & 1)) * (g > 0 ? 1.0f : .93f), up = norm(nn + s * (g * -.2f));
            m.quad(a, b, q + way * (hw * .92f), q - way * (hw * .92f), c * .9f, up);
            m.quad(q - way * (hw * .92f), q + way * (hw * .92f), e + way * (hw * .72f), e - way * (hw * .52f), c, up);
        }
    if (fine) hose(m, { o, o + way * (L * .5f) - nn * (L * .06f), o + way * (L * .92f) - nn * (L * .20f) }, { L * .012f, L * .008f, L * .003f }, 4, mix(col, V(1, 1, .7f), .35f), false);
}
static void blades(Mold& m, int n, float patch_, float H, float w, float bend, bool fine, vec3 a, vec3 b, Rng& r) { // grass, each one a ribbon
    for (int i = 0; i < n; i++) {
        const float an = i * GOLD, e = sqrtf((i + .5f) / n), h = H * r(.6f, 1), k = bend * r(.5f, 1.2f);
        const vec3 p = round_(an) * (patch_ * e), d = norm(round_(an + r(-.5f, .5f)));
        petal(m, p - UP * (h * .02f), UP, d, { h, w * (fine ? 1 : 1.8f), .05f + .25f * e, k, .3f, .9f, 0 }, 1, fine ? 6 : 3, a * r(.7f, .95f), mix(a, b, r()) * r(.95f, 1.1f));
    }
}

// ---- bushes and climbers
static const char* const BUSHES[] = { "rose bush", "hydrangea", "hibiscus", "berry bush", "bougainvillea", "heather", "broom", "hedge", "clipped ball", "clipped spiral", "hanging ivy", "ivy on a stone", "wisteria", "rose arch", "grapevine", "bamboo", "banana", "monstera", "cattails", "pampas grass", "tumbleweed", "brambles" };
enum { BU_ROSE, BU_HYDRANGEA, BU_HIBISCUS, BU_BERRY, BU_BOUGAIN, BU_HEATHER, BU_BROOM, BU_HEDGE, BU_BALL, BU_SPIRAL, BU_IVY, BU_STONE, BU_WISTERIA, BU_ARCH, BU_GRAPES, BU_BAMBOO, BU_BANANA, BU_MONSTERA, BU_CATTAIL, BU_PAMPAS, BU_TUMBLE, BU_BRAMBLE };
enum { BS_WHAT, BS_TALL, BS_WIDE, BS_MANY, BS_LEAVES, BS_LEAF, BS_FLOWERS, BS_HEAD, BS_BENT, BS_GLOW };
static const Knob BUSH[] = {
    { "what", 0, 21, 1, 0, BUSHES },
    { "height, m", .1f, 14, .05f, 0, 0 },
    { "width", .3f, 4, .01f, 0, 0 },
    { "how many stems", 1, 40, 1, 0, 0 },
    { "leaves", 0, 1.6f, .01f, "leaves", 0 },
    { "leaf size", .4f, 2.5f, .01f, 0, 0 },
    { "flowers, fruit", 0, 1.5f, .01f, "flowers", 0 },
    { "their size", .4f, 2.5f, .01f, 0, 0 },
    { "bent", 0, 1, .01f, 0, 0 },
    { "they glow", 0, 1, 1, 0, NOYES },
};
static void bush(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[BS_WHAT], many = (int)v[BS_MANY];
    const float W = v[BS_WIDE], full = v[BS_LEAVES], ls = v[BS_LEAF], fl = v[BS_FLOWERS], hs = v[BS_HEAD], bent = v[BS_BENT];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2], WH = V(1, 1, 1), A2 = mix(A, V(.72f, .80f, .30f), .22f);
    const bool lit = v[BS_GLOW] > .5f;
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 72);
    const Dress k = { B, C, A, 14, 1, lit, fine ? 1 : 0 };
    auto flowersOn = [&](const std::vector<Lobe>& b, int what_, int n, float s, int petals, float away) { // evenly over the skin
        std::vector<vec3> put;
        Dress d = k;
        d.petals = petals;
        const int c = (int)(n * fl * (fine ? 1 : .25f) + .5f);
        for (int i = 0; i < c * 12 && (int)put.size() < c; i++) {
            vec3 p, o;
            if (!onSkin(b, r, 1.05f, p, o)) continue;
            bool close = false;
            for (vec3 w : put) close = close || len(w - p) < s * away;
            if (close) continue;
            put.push_back(p);
            blossom(m, what_, p + o * (s * .12f), norm(o + UP * .35f + r.dir() * .15f), s * r(.8f, 1.1f) * (fine ? 1 : 1.35f), d, r);
        }
    };
    const int leaves = (int)((fine ? 2300 : 230) * full);
    if (what <= BU_BOUGAIN) {
        const std::vector<Lobe> b = dome(tmax(3, tmin(many, 16)), W, r);
        const float L = .075f * ls * (what == BU_HYDRANGEA ? 1.7f : what == BU_HIBISCUS ? 1.35f : 1);
        foliage(m, b, (int)(leaves * (what == BU_HYDRANGEA ? .55f : 1)), L, A, A2, fine, r);
        for (int i = 0; i < 5; i++) hose(m, { V(0, -.03f, 0) + round_(i * GOLD) * .03f, round_(i * GOLD) * (W * .16f) + UP * .3f }, { .018f, .010f }, fine ? 5 : 3, mix(C, V(.35f, .26f, .18f), .8f), false);
        const float room = tmax(1.0f, W);
        if (what == BU_ROSE) flowersOn(b, BL_ROSE, (int)(20 * room), .072f * hs, 11, 1.9f);
        else if (what == BU_HYDRANGEA) flowersOn(b, BL_STARS, (int)(17 * room), .135f * hs, 10, 1.55f);
        else if (what == BU_HIBISCUS) flowersOn(b, BL_HIBISCUS, (int)(17 * room), .105f * hs, 5, 1.9f);
        else if (what == BU_BERRY) {
            m.glow = lit;
            for (int i = 0; i < (int)((fine ? 60 : 22) * fl); i++) {
                vec3 p, d;
                if (!onSkin(b, r, 1.07f, p, d)) continue;
                const vec3 c = mix(B, C, r() < .25f ? .7f : 0);
                for (int j = 0; j < (fine ? 4 : 1); j++) {
                    const vec3 e = p + d * (.022f * hs) + r.dir() * (fine ? .026f * hs : 0) - UP * .012f;
                    orb(m, e, (fine ? .0145f : .032f) * hs, fine ? 6 : 4, fine ? 4 : 3, [&](vec3 w) { return mix(c * (.6f + .4f * clampf(w.y + .5f, 0, 1)), WH, .55f * smooth(.75f, 1, dot(w, V(.4f, .8f, .4f)))); });
                }
            }
            m.glow = false;
        } else { // bracts in heaps, and sprays that hang over
            m.glow = lit;
            for (int i = 0; i < (int)((fine ? 1500 : 170) * fl); i++) {
                vec3 p, d;
                if (!onSkin(b, r, 1.03f, p, d) || noise(p * 4.5f + V(9, 9, 9), sd) < .40f) continue;
                sprig(m, p, norm(d * .8f + r.dir()), norm(d + UP * .3f), .06f * hs * (fine ? 1 : 2.2f), .024f * hs * (fine ? 1 : 2.2f), mix(B, C, r(0, .5f)) * r(.85f, 1.1f));
            }
            for (int i = 0; i < (fine ? 14 : 5); i++) {
                vec3 p, d;
                if (!onSkin(b, r, .9f, p, d) || d.y < 0) continue;
                const vec3 e = p + d * .20f + UP * (.10f), t = e + V(d.x, 0, d.z) * .20f - UP * (.12f + .20f * bent);
                hose(m, { p, e, t }, { .006f, .004f }, 3, mix(A, V(.4f, .3f, .2f), .5f), false);
                for (int j = 0; j < (int)(26 * fl) && fine; j++) sprig(m, onLine({ p, e, t }, r(.3f, 1)), r.dir(), norm(d + UP), .055f * hs, .022f * hs, mix(B, C, r(0, .5f)) * r(.85f, 1.1f));
            }
            m.glow = false;
        }
    } else if (what == BU_HEATHER || what == BU_BROOM) {
        const bool broom = what == BU_BROOM;
        const int n = (int)((fine ? 40 : 14) + many * (fine ? 5 : 1));
        if (!broom) pillow(m, V(0, 0, 0), V(W * .36f, 0, 0), V(0, .30f, 0), V(0, 0, W * .36f), 1, fine ? 12 : 6, fine ? 8 : 4, A * .5f);
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .5f) / n), a = i * GOLD, h = (broom ? r(.65f, 1) : r(.75f, 1)) * sqrtf(1 - .6f * e * e);
            const vec3 d = round_(a), p = d * (broom ? .06f * e : W * .40f * e), t = d * (W * .5f * e) + UP * h, mid = mix(p, t, .5f) + UP * (.08f + .1f * bent);
            hose(m, { p, mid, t }, { .008f * (fine ? 1 : 2), .003f }, 3, mix(A, C, .3f) * r(.8f, 1.05f), false);
            const int c = (int)((fine ? broom ? 20 : 34 : broom ? 4 : 7) * tmax(full, fl));
            for (int j = 0; j < c; j++) {
                const float s = r(broom ? .3f : .08f, 1), big = (fine ? 1.0f : 2.4f) * (broom ? .058f : .042f);
                const vec3 b = onLine({ p, mid, t }, s), w = norm(r.dir() + UP * .7f);
                const bool blooms = r() < fl * (broom ? .8f : 1.5f * s - .5f);
                m.glow = lit && blooms;
                sprig(m, b, w, norm(d * e + UP * .6f + r.dir() * .3f), big * (blooms ? hs : ls), big * .36f * (blooms ? hs * 1.2f : ls), (blooms ? mix(B, WH, r(0, .22f)) : mix(A, A2, r())) * r(.82f, 1.08f));
                m.glow = false;
            }
        }
    } else if (what == BU_HEDGE) {
        const float X = W * .5f, Z = tmin(.30f, W * .35f);
        brick(m, V(0, .47f, 0), V(X * .93f, 0, 0), V(0, .49f, 0), V(0, 0, Z * .88f), A * .42f);
        const float faces[3] = { 2 * X * 1 * 2, 2 * Z * 2, 2 * X * 2 * Z }, sum = faces[0] + faces[1] + faces[2];
        const int n = (int)(leaves * 1.5f * tmin(2.2f, tmax(.7f, W * .6f)));
        for (int i = 0; i < n; i++) {
            float w = r() * sum;
            const float a = r(-1, 1), b = r(), g = r() < .5f ? -1.0f : 1.0f;
            vec3 p, d;
            if ((w -= faces[0]) < 0) p = V(a * X, b, g * Z), d = V(0, 0, g);
            else if ((w -= faces[1]) < 0) p = V(g * X, b, a * Z), d = V(g, 0, 0);
            else p = V(a * X, 1, (b * 2 - 1) * Z), d = UP;
            p = p + d * (.02f * bumpy(p, 5, sd) - .02f);
            p.y = tmax(.01f, p.y);
            const bool blooms = r() < fl * .12f;
            const float big = (fine ? .075f : .20f) * (blooms ? hs : ls);
            m.glow = lit && blooms;
            sprig(m, p, norm(d * .35f + r.dir() * .8f), norm(d + UP * .25f + r.dir() * .25f), big, big * .30f, (blooms ? B : mix(A, A2, r())) * (.68f + .36f * p.y) * r(.88f, 1.08f));
            m.glow = false;
        }
    } else if (what == BU_BALL || what == BU_SPIRAL) {
        std::vector<Lobe> b;
        const float R = W * .5f;
        if (what == BU_BALL) {
            const int balls = tmax(1, tmin(3, many));
            float y = 1;
            for (int i = 0; i < balls; i++) {
                const float k1 = tmin(R, .42f) * (1 - .22f * (balls - 1 - i)) / (balls > 1 ? 1.45f : 1);
                y -= k1;
                const Lobe l = { UP * y, k1 };
                b.push_back(l);
                y -= k1 * 1.35f;
            }
        } else
            for (int i = 0; i < 34; i++) { // a cone with a groove winding up it
                const float t = i / 33.0f, w = t * tmax(2, tmin(many, 6)) * 2 * PI, k1 = lerpf(.155f, .06f, t);
                const Lobe l = { round_(w) * (tmax(.0f, R * (1 - t) - .06f)) + UP * lerpf(.17f, .95f, t), k1 };
                b.push_back(l);
            }
        trunkOf(m, { V(0, -.03f, 0), V(.01f, .3f, 0), V(0, .93f, 0) }, { .035f, .026f, .012f }, fine, C, sd);
        foliage(m, b, (int)(leaves * 1.35f), .042f * ls, A, A2, fine, r);
        if (fl > .02f) flowersOn(b, BL_DAISY, 22, .035f * hs, 5, 2.4f);
    } else if (what == BU_IVY) {
        for (int i = 0; i < many; i++) {
            const float x = many > 1 ? (i / (many - 1.0f) - .5f) * W : 0, L = i == many / 2 ? 1 : r(.35f, .97f), ph = r(0, 6.28f);
            const vec3 p = V(x + r(-.02f, .02f), 1, r(-.05f, .05f));
            std::vector<vec3> l;
            for (int j = 0; j <= 6; j++) l.push_back(p + V(.035f * sinf(j * 1.3f + ph) * j / 6, -L * j / 6, .03f * cosf(j * 1.1f + ph) * j / 6 * (1 + bent)));
            hose(m, l, { .005f, .002f }, 3, C, false);
            const int c = tmax(2, (int)((fine ? 46 : 9) * L * full * tmin(1.0f, 24.0f / many)));
            for (int j = 0; j < c; j++) {
                const vec3 b = onLine(l, r(.0f, 1)), d = norm(round_(r(0, 6.28f)) - UP * .9f), nn = norm(V(d.x, .55f, d.z));
                const float big = .070f * ls * r(.6f, 1.15f) * (fine ? 1 : 2);
                const bool blooms = r() < fl * (fine ? .16f : .30f);
                m.glow = lit && blooms;
                if (blooms) bellAt(m, b, norm(V(d.x, .25f, d.z)), .062f * hs * r(.8f, 1.1f) * (fine ? 1 : 1.3f), fine ? 8 : 4, B * r(.85f, 1.08f), mix(B, WH, .75f));
                else sprig(m, b, d, nn, big, big * .42f, mix(A, A2, r()) * r(.75f, 1.08f));
                m.glow = false;
            }
        }
    } else if (what == BU_STONE) {
        auto P = [&](vec3 d) { return V(d.x * W * .5f, d.y * .95f, d.z * W * .42f) * (1 + .38f * bumpy(d, 1.4f, sd)); };
        net(
            m, fine ? 30 : 11, fine ? 15 : 6, true, BODY, [&](float u, float t) { return P(V(sinf(t * 1.75f) * cosf(2 * PI * u), cosf(t * 1.75f), sinf(t * 1.75f) * sinf(2 * PI * u))); },
            [&](float, float, vec3 p, vec3) { return C * (.70f + .5f * noise(p * 5.0f + V(30, 30, 30), sd)); });
        for (int i = 0; i < (int)(leaves * .9f); i++) {
            vec3 d = r.dir();
            d.y = fabsf(d.y);
            if (noise(d * 1.9f + V(12, 12, 12), sd + 4) < .62f - .24f * tmin(full, 1.4f)) continue;
            const vec3 p = P(d) * 1.015f, nn = norm(d + UP * .1f), way = norm(cross(nn, r.dir()) - UP * .5f + nn * .3f);
            const float big = .075f * ls * r(.6f, 1.15f) * (fine ? 1 : 2.4f);
            const bool blooms = r() < fl * .25f;
            m.glow = lit && blooms;
            sprig(m, p, way, nn, big, big * .42f, (blooms ? B : mix(A, A2, r())) * r(.72f, 1.05f));
            m.glow = false;
        }
    } else if (what == BU_WISTERIA) {
        const float X = W * .5f, Z = tmin(.42f, W * .32f);
        const vec3 wood = C;
        for (int i = 0; i < 4; i++) brick(m, V(i & 1 ? X : -X, .40f, i & 2 ? Z : -Z), V(.022f, 0, 0), V(0, .42f, 0), V(0, 0, .022f), wood * r(.88f, 1));
        for (int i = 0; i < 2; i++) brick(m, V(0, .84f, i ? Z : -Z), V(X * 1.12f, 0, 0), V(0, .025f, 0), V(0, 0, .016f), wood * .95f);
        const int slats = tmax(4, (int)(W * 5));
        for (int i = 0; i < slats; i++) brick(m, V(lerpf(-X * 1.05f, X * 1.05f, i / (slats - 1.0f)), .88f, 0), V(.012f, 0, 0), V(0, .018f, 0), V(0, 0, Z * 1.28f), wood * r(.85f, 1));
        for (int two = 0; two < 2; two++) { // it winds up two of the posts
            std::vector<vec3> l;
            for (int j = 0; j <= 14; j++) l.push_back(V(two ? X : -X, .87f * j / 14, two ? Z : -Z) + round_(j * 1.05f) * .042f);
            hose(m, l, { .020f, .016f, .014f }, fine ? 5 : 3, V(.42f, .34f, .27f), false);
        }
        for (int i = 0; i < (int)(leaves * .8f); i++) {
            const vec3 p = V(r(-1, 1) * X * 1.1f, .90f + r(0, .10f), r(-1, 1) * Z * 1.25f);
            if (noise(p * 5.0f + V(7, 7, 7), sd) < .34f) continue;
            const float big = .070f * ls * (fine ? 1 : 2.2f);
            sprig(m, p, norm(r.dir() + UP * .1f), norm(UP + r.dir() * .5f), big, big * .28f, mix(A, A2, r()) * r(.75f, 1.08f));
        }
        const int c = (int)(tmax(6, many) * 1.6f * fl * (fine ? 1 : .6f));
        for (int i = 0; i < c; i++) { // the clusters that hang through
            const vec3 p = V(r(-1, 1) * X, .87f, r(-1, 1) * Z * 1.1f);
            const float L = .30f * hs * r(.6f, 1.1f), w = .040f * hs;
            const int f = fine ? 34 : 6;
            hose(m, { p, p - UP * L }, { .003f }, 3, A, false);
            m.glow = lit;
            for (int j = 0; j < f; j++) {
                const float t = (j + .5f) / f;
                const vec3 d = round_(j * GOLD);
                sprig(m, p - UP * (L * t) + d * (w * (1.05f - t) * .5f), norm(d - UP * .8f), norm(d + UP * .2f), w * (1.25f - .75f * t) * (fine ? 1 : 1.7f), w * .5f * (1.1f - .6f * t) * (fine ? 1 : 1.7f), mix(B, WH, .35f * (1 - t)) * r(.85f, 1.05f));
            }
            m.glow = false;
        }
    } else if (what == BU_ARCH) {
        const float X = W * .5f, up = tmax(.2f, 1 - X), Z = .13f;
        auto at = [&](float t) { // from one foot over to the other
            const float side = up, arc = PI * X, s = t * (2 * side + arc);
            if (s < side) return V(-X, s, 0);
            if (s < side + arc) return V(-cosf((s - side) / X) * X, up + sinf((s - side) / X) * tmin(X, 1 - up), 0);
            return V(X, 2 * side + arc - s, 0);
        };
        for (int g = -1; g <= 1; g += 2) {
            std::vector<vec3> l;
            for (int j = 0; j <= (fine ? 30 : 12); j++) l.push_back(at(j / (fine ? 30.0f : 12.0f)) + V(0, 0, g * Z));
            hose(m, l, { .011f }, fine ? 5 : 3, C, true);
        }
        for (int j = 1; j < 16; j++) hose(m, { at(j / 16.0f) - V(0, 0, Z), at(j / 16.0f) + V(0, 0, Z) }, { .007f }, 3, C * .9f, false);
        for (int i = 0; i < (int)(leaves * 1.1f); i++) {
            const float t = r();
            const vec3 o = at(t), d = norm(r.dir() + norm(o - V(0, up * .6f, 0)) * .7f), p = o + V(0, 0, r(-1, 1) * Z) + d * r(.01f, .05f + .03f * noise(o * 6.0f + V(5, 5, 5), sd));
            const float big = .058f * ls * (fine ? 1 : 2.3f);
            sprig(m, V(p.x, tmax(.01f, p.y), p.z), norm(d * .5f + r.dir()), norm(d + UP * .3f), big, big * .30f, mix(A, A2, r()) * r(.72f, 1.06f));
        }
        const int c = (int)(38 * fl * (fine ? 1 : .24f));
        Dress d1 = k;
        d1.petals = 10;
        for (int i = 0; i < c; i++) {
            const vec3 o = at(clampf((i + r(.1f, .9f)) / tmax(1, c), .04f, .96f)), d = norm(norm(o - V(0, up * .5f, 0)) * .7f + V(0, 0, i & 1 ? 1.0f : -1.0f) + r.dir() * .4f);
            blossom(m, BL_ROSE, o + V(0, 0, (i & 1 ? 1 : -1) * Z * r(.3f, 1)) + d * .045f, d, .044f * hs * r(.8f, 1.15f) * (fine ? 1 : 1.4f), d1, r);
        }
    } else if (what == BU_GRAPES) {
        const float X = W * .5f;
        const int posts = tmax(2, tmin(5, (int)(W + 1.5f)));
        for (int i = 0; i < posts; i++) hose(m, { V(lerpf(-X, X, i / (posts - 1.0f)), -.03f, 0), V(lerpf(-X, X, i / (posts - 1.0f)), 1, 0) }, { .022f }, fine ? 6 : 4, V(.52f, .44f, .34f));
        for (float y : { .52f, .92f }) rod(m, V(-X, y, 0), V(X, y, 0), .004f, .004f, 3, V(.6f, .6f, .6f));
        const int vines = tmax(1, tmin(many, 6));
        for (int i = 0; i < vines; i++) {
            const float x = lerpf(-X, X, (i + .5f) / vines), arm = X / vines;
            trunkOf(m, { V(x, -.02f, 0), V(x + .03f, .22f, .02f), V(x - .02f, .40f, -.01f), V(x, .53f, 0) }, { .030f, .022f, .020f, .018f }, fine, C, sd + i);
            for (int g = -1; g <= 1; g += 2) hose(m, { V(x, .53f, 0), V(x + g * arm * .5f, .56f, .02f), V(x + g * arm, .60f, 0) }, { .012f, .006f }, 4, C * .9f, false);
            for (int j = 0; j < (fine ? 7 : 0); j++) hose(m, { V(x + r(-1, 1) * arm, .56f, 0), V(x + r(-1, 1) * arm, r(.88f, 1.0f), r(-.1f, .1f)) }, { .005f }, 3, mix(A, C, .4f), false);
        }
        for (int i = 0; i < (int)(leaves * .7f * tmin(1.6f, W * .5f)); i++) {
            const vec3 p = V(r(-1, 1) * X, r(.50f, 1.0f), r(-.11f, .11f)), d = norm(V(r(-.5f, .5f), .15f, p.z * 9));
            const float big = .090f * ls * (fine ? 1 : 2);
            sprig(m, p, norm(r.dir() - UP * .5f + d * .5f), norm(d + UP * .3f), big, big * .46f, mix(A, A2, r()) * r(.75f, 1.08f));
        }
        m.glow = lit;
        for (int i = 0; i < (int)(vines * (fine ? 5 : 3) * fl); i++) {
            const vec3 p = V(r(-1, 1) * X, r(.52f, .66f), (i & 1 ? 1 : -1) * r(.07f, .13f));
            for (int j = 0; j < (fine ? 17 : 2); j++) {
                const float t = (j + .5f) / (fine ? 17 : 2), w = .042f * hs * sinf(PI * (.25f + .7f * t));
                orb(m, p - UP * (.17f * hs * t) + round_(j * GOLD) * (fine ? w : 0), (fine ? .0185f : .052f * (1.2f - t)) * hs, 5, 3, [&](vec3 d) { return B * (.75f + .35f * d.y) * (j % 3 ? 1.0f : .85f); });
            }
        }
        m.glow = false;
    } else if (what == BU_BAMBOO) {
        const int n = tmin(many, 26);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = sqrtf((i + .3f) / n), H = i ? r(.55f, .97f) : 1, th = .0065f * r(.75f, 1.15f);
            const vec3 p = round_(a) * (W * .28f * e), over = round_(a + r(-.6f, .6f)) * (.06f + .30f * bent * r(.5f, 1)) * H, c = mix(A2, C, r(0, .6f)) * r(.85f, 1.05f);
            std::vector<vec3> l;
            for (int j = 0; j <= 5; j++) l.push_back(p + UP * (H * (j / 5.0f - .01f)) + over * powf(j / 5.0f, 3));
            worm(m, l, { th * (fine ? 1 : 1.6f), th * .85f * (fine ? 1 : 1.6f), th * .25f }, fine ? 7 : 3, fine ? 30 : 5, [&](float t, float, vec3, vec3) { return c * (fine && fmodf(t * 30, 2) < .5f ? .72f : 1); });
            for (int j = 1; j < (fine ? 15 : 0); j++) donut(m, onLine(l, j / 15.0f), V(1, 0, 0), V(0, 0, 1), th * (1 - .6f * j / 15), th * .28f, 6, 3, [&](vec3) { return mix(c, WH, .35f); });
            const int s = tmax(1, (int)((fine ? 150 : 15) * full * tmin(1.0f, 9.0f / n) + .5f));
            for (int j = 0; j < s; j++) {
                const float t = r(.36f, 1), big = .062f * ls * r(.7f, 1.2f) * (fine ? 1 : 2);
                const vec3 b = onLine(l, t) + round_(r(0, 6.28f)) * r(.0f, .10f * (1.2f - t * .6f)), d = norm(round_(r(0, 6.28f)) - UP * r(.1f, .9f));
                sprig(m, b, d, norm(UP + d * .4f), big, big * .115f * (fine ? 1 : 1.8f), mix(A, A2, r()) * r(.78f, 1.1f));
            }
        }
    } else if (what == BU_BANANA) {
        const int n = tmin(many, 5);
        for (int i = 0; i < n; i++) {
            const float H = i ? r(.35f, .75f) : 1, a = i * GOLD + sd;
            const vec3 p = round_(a) * (i ? W * .28f : 0);
            trunkOf(m, { p - UP * .02f, p + UP * (H * .25f), p + UP * (H * .52f) }, { .055f * H, .044f * H, .030f * H }, fine, mix(A2, C, .45f), sd + i);
            const int c = tmax(3, (int)(9 * full));
            for (int j = 0; j < c; j++) {
                const vec3 d = round_(j * GOLD + a);
                const float young = j / (float)c;
                petal(m, p + UP * (H * (.50f + .03f * young)), UP, d, { H * .62f * r(.85f, 1.05f), H * .17f * ls, lerpf(.72f, .08f, young), lerpf(1.45f, .8f, young) * (.7f + .6f * bent), .22f, .25f, fine ? .16f : 0 }, fine ? 6 : 2, fine ? 16 : 4, mix(A, A2, .5f) * .85f, mix(A, A2, r()) * r(.92f, 1.1f), .22f);
            }
            if (i || fl < .05f) continue;
            const vec3 d = round_(a + 2), t = p + UP * (H * .50f) + d * .12f;
            hose(m, { p + UP * (H * .52f), t, t + d * .05f - UP * .12f, t + d * .055f - UP * .30f }, { .016f, .013f, .009f }, 5, A * .8f, false);
            for (int j = 0; j < (int)((fine ? 30 : 9) * fl); j++) {
                const vec3 w = round_(j * GOLD), b = t + d * .045f - UP * (.05f + .13f * j / (30.0f * fl) * (fine ? 1 : 3)) + w * .015f;
                hose(m, { b, b + w * (.030f * hs), b + w * (.045f * hs) + UP * (.035f * hs) }, { .008f * hs, .010f * hs, .004f * hs }, fine ? 5 : 3, mix(C, A2, r(0, .5f)));
            }
            pillow(m, t + d * .055f - UP * .325f, V(.022f, 0, 0) * hs, V(0, .045f, 0) * hs, V(0, 0, .022f) * hs, 1, fine ? 8 : 4, fine ? 6 : 3, B);
        }
    } else if (what == BU_MONSTERA) {
        const int n = tmin(many, 24);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = sqrtf((i + .5f) / n), h = lerpf(.92f, .30f, e) * r(.85f, 1.05f), L = .36f * ls * r(.75f, 1.1f);
            const vec3 d = round_(a), t = d * (W * .32f * e) + UP * h, way = norm(d - UP * (.25f + .6f * bent * r())), nn = norm(UP + d * .35f);
            hose(m, { d * .02f - UP * .02f, d * (W * .12f * e) + UP * (h * .6f), t }, { .013f, .009f, .007f }, fine ? 5 : 3, A * .8f, false);
            splitLeaf(m, t, way, norm(nn - way * dot(nn, way)), L, L * 1.05f, fine ? 6 : 4, fine, mix(A, A2, r()) * r(.82f, 1.05f));
        }
        if (fl > .02f)
            for (int i = 0; i < (int)(3 * fl + .9f); i++) {
                const vec3 d = round_(i * 2.3f + 1), b = d * (W * .10f), t = b + d * .05f + UP * .62f;
                hose(m, { b, t }, { .010f }, fine ? 5 : 3, A * .85f, false);
                m.glow = lit;
                net(m, fine ? 18 : 7, fine ? 6 : 2, true, BODY, [&](float u, float w) { // one petal rolled into a funnel, with a tip on one side
                    const float g = 2 * PI * u, far1 = .5f + .5f * cosf(g);
                    return t + round_(g + i * 2.3f + 1) * ((.012f + .070f * powf(w, 1.7f) * (.8f + .5f * far1 * far1)) * hs) + UP * (.19f * hs * w * (.72f + .42f * powf(far1, 3) - .22f * w * w * far1));
                }, [&](float, float w, vec3, vec3) { return mix(mix(A, B, .5f), B, smooth(0, .4f, w)); });
                hose(m, { t, t + UP * (.13f * hs) }, { .012f * hs, .008f * hs }, fine ? 6 : 3, C);
                m.glow = false;
            }
    } else if (what == BU_CATTAIL) {
        blades(m, (int)((fine ? 9 + many * 2 : 6 + many * .7f) * tmin(full, 1.3f)), W * .30f, .93f, .024f * ls, .35f + .9f * bent, fine, A, A2, r);
        for (int i = 0; i < many; i++) {
            const float a = i * GOLD + 1, e = sqrtf((i + .3f) / many), H = i ? r(.68f, .98f) : 1;
            const vec3 p = round_(a) * (W * .28f * e), lean = round_(a) * (.03f + .12f * bent);
            const auto l = stalk(m, p, lean, H, .0055f * (fine ? 1 : 1.6f), .003f * (fine ? 1 : 1.6f), 3, 3, A * .9f);
            if (r() > fl) continue;
            const vec3 b = onLine(l, .80f), t = onLine(l, .80f + .155f * tmin(hs, 1.2f));
            m.glow = lit;
            hose(m, { b, mix(b, t, .06f), mix(b, t, .94f), t }, { .005f, .017f * hs, .017f * hs, .005f }, fine ? 8 : 4, B * r(.85f, 1.1f));
            m.glow = false;
        }
    } else if (what == BU_PAMPAS) {
        blades(m, (int)((fine ? 110 : 26) * tmin(full, 1.4f)), .055f * W, .74f, .014f * ls, 1.35f + .8f * bent, fine, A, A2, r);
        for (int i = 0; i < many; i++) {
            const float a = i * GOLD, e = sqrtf((i + .3f) / many), H = i ? r(.72f, .98f) : 1, f = .30f * hs;
            const auto l = stalk(m, round_(a) * (.05f * e), round_(a) * (W * .22f * e + .08f * bent), H, .006f * (fine ? 1 : 1.5f), .002f, 3, 4, mix(A2, C, .6f));
            const int c = (int)((fine ? 95 : 13) * tmin(fl, 1.2f) * tmin(1.0f, 14.0f / many));
            m.glow = lit;
            for (int j = 0; j < c; j++) {
                const float t = (j + .5f) / c, w = sinf(PI * clampf(t * .85f + .12f, 0, 1));
                const vec3 d = round_(j * GOLD), b = onLine(l, 1 - f + f * t);
                sprig(m, b, norm(d * (.8f * w + .15f) + UP * .9f), norm(d + UP * .3f), (.045f + .045f * w) * hs * (fine ? 1 : 1.5f), .0095f * hs * (fine ? 1 : 2.8f), mix(B, C, r(0, .6f)) * r(.88f, 1.06f));
            }
            m.glow = false;
        }
    } else if (what == BU_TUMBLE) {
        const int n = (fine ? 30 : 12) + many * (fine ? 5 : 1);
        for (int i = 0; i < n; i++) {
            const vec3 d = r.dir(), e = norm(cross(d, r.dir()) + V(1e-4f, 0, 0)), c = V(0, .48f, 0);
            const float a0 = r(0, 6.28f), arc = r(1.2f, 2.6f), R = .46f * r(.55f, 1);
            std::vector<vec3> l;
            for (int j = 0; j <= (fine ? 6 : 3); j++) {
                const float t = j / (fine ? 6.0f : 3.0f), w = a0 + arc * t;
                l.push_back(c + V((d.x * cosf(w) + e.x * sinf(w)) * W, d.y * cosf(w) + e.y * sinf(w), (d.z * cosf(w) + e.z * sinf(w)) * W) * (R * lerpf(.45f, 1, sinf(PI * (.15f + .7f * t)))));
            }
            const vec3 col = mix(C, A, r()) * r(.75f, 1.1f);
            hose(m, l, { .007f * (fine ? 1 : 1.8f), .005f, .003f }, 3, col, false);
            for (int j = 0; j < (fine ? 5 : 0); j++) {
                const vec3 b = onLine(l, r(.2f, 1));
                hose(m, { b, b + norm(r.dir() + norm(b - c)) * r(.05f, .12f) }, { .003f, .001f }, 3, col * 1.08f, false);
            }
        }
    } else { // brambles
        const int n = tmin(many, 22);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, H = i ? r(.5f, .95f) : 1, X = W * .5f * r(.6f, 1);
            const vec3 d = round_(a), p = d * (.06f * W);
            const std::vector<vec3> l = { p - UP * .02f, p + d * (X * .22f) + UP * (H * .72f), p + d * (X * .58f) + UP * (H * .92f), p + d * X + UP * (H * lerpf(.62f, .12f, bent)) };
            worm(m, l, { .012f, .010f, .007f, .003f }, fine ? 5 : 3, fine ? 12 : 4, C * r(.8f, 1.1f));
            for (int j = 0; j < (fine ? 14 : 0); j++) { // thorns
                const vec3 b = onLine(l, r()), w = r.dir();
                m.tri(b + UP * .006f, b - UP * .006f, b + w * .028f, C * .6f, w);
            }
            const int c = (int)((fine ? 80 : 11) * full);
            for (int j = 0; j < c; j++) {
                const vec3 b = onLine(l, r(.12f, 1)) + r.dir() * .05f, w = norm(r.dir() + d * .3f);
                const float big = .078f * ls * r(.7f, 1.1f) * (fine ? 1 : 2);
                sprig(m, V(b.x, tmax(.01f, b.y), b.z), w, norm(UP + d * .4f + r.dir() * .3f), big, big * .32f, mix(A, A2, r()) * r(.7f, 1.05f));
            }
            for (int j = 0; j < (int)((fine ? 7 : 3) * fl); j++) {
                const vec3 b = onLine(l, r(.4f, 1)) + r.dir() * .05f;
                m.glow = lit;
                if (j % 3 == 2 && fine) {
                    Dress w = k;
                    w.a = V(.96f, .92f, .94f), w.petals = 5;
                    blossom(m, BL_DAISY, b + UP * .03f, norm(UP + r.dir() * .7f), .034f * hs, w, r);
                } else if (fine)
                    for (int s = 0; s < 6; s++) orb(m, b + V(cosf(s * GOLD) * .012f, (s - 2.5f) * .0062f, sinf(s * GOLD) * .012f) * hs, .0108f * hs, 4, 3, [&](vec3 w) { return mix(B, WH, .30f * smooth(.4f, 1, w.y)); });
                else sprig(m, b, UP, d, .045f * hs, .020f * hs, B);
                m.glow = false;
            }
        }
    }
    if (m.v.empty()) hose(m, { V(0, 0, 0), V(0, 1, 0) }, { .02f, .005f }, 4, C);
    sized(m, out, v[BS_TALL]);
}

// ---- cacti and succulents
static const char* const CACTI[] = { "saguaro", "barrel", "prickly pear", "organ pipe", "rosettes", "aloe", "ocotillo", "living stones" };
enum { CA_SAGUARO, CA_BARREL, CA_PEAR, CA_ORGAN, CA_ROSETTE, CA_ALOE, CA_WHIPS, CA_STONES };
enum { CC_WHAT, CC_TALL, CC_MANY, CC_THICK, CC_RIBS, CC_SPINES, CC_FLOWERS, CC_SPREAD };
static const Knob CACTUS[] = {
    { "what", 0, 7, 1, 0, CACTI },
    { "height, m", .03f, 16, .01f, 0, 0 },
    { "how many", 1, 40, 1, 0, 0 },
    { "thick", .4f, 2.5f, .01f, 0, 0 },
    { "ribs", 5, 30, 1, 0, 0 },
    { "spines", 0, 1, .01f, 0, 0 },
    { "flowers", 0, 1, .01f, 0, 0 },
    { "spread out", .2f, 2.5f, .01f, 0, 0 },
};
struct Ribbed { // a column with ribs, along a line, round at the end
    std::vector<vec3> c, x, y;
    std::vector<float> r;
    int ribs;
    vec3 at(float u, int j, float out) const {
        const float a = 2 * PI * u, k = .86f + .14f * fabsf(cosf(a * ribs * .5f)) + out;
        return c[j] + (x[j] * cosf(a) + y[j] * sinf(a)) * (r[j] * k);
    }
};
static Ribbed ribbed(Mold& m, const std::vector<vec3>& line, float R0, float R1, int ribs, bool fine, vec3 a, float spines, vec3 spine, Rng& r) {
    const int rows = fine ? 22 : 6, n = fine ? ribs * 2 : tmin(ribs, 7); // two corners to a rib: its ridge and its furrow
    float L = 0;
    for (size_t i = 0; i + 1 < line.size(); i++) L += len(line[i + 1] - line[i]);
    Ribbed o;
    o.ribs = fine ? ribs : 0;
    const float cap = clampf(R1 / tmax(1e-4f, L), .03f, .5f);
    for (int j = 0; j <= rows; j++) {
        float t = j / (float)rows;
        t = t < .75f ? t / .75f * (1 - cap) : 1 - cap + cap * sinf((t - .75f) / .25f * PI * .5f); // more rows where it gets round
        o.c.push_back(onLine(line, t));
        const float e = clampf((t - 1 + cap) / cap, 0, 1);
        o.r.push_back(lerpf(R0, R1, clampf(t * 1.6f, 0, 1)) * sqrtf(tmax(0.0f, 1 - e * e)));
    }
    for (int j = 0; j <= rows; j++) {
        const vec3 d = norm(o.c[tmin(rows, j + 1)] - o.c[tmax(0, j - 1)] + V(0, 1e-7f, 0)), side = cross(d, V(.31f, 0, .95f)), k = j ? o.x[j - 1] - d * dot(o.x[j - 1], d) : side;
        o.x.push_back(norm(len(k) > 1e-4f ? k : side));
        o.y.push_back(cross(d, o.x[j]));
    }
    net(m, n, rows, true, BODY, [&](float u, float v) { return o.at(u, (int)(v * rows + .5f), 0); }, [&](float u, float v, vec3, vec3) { return a * (fine ? .68f + .38f * fabsf(cosf(PI * u * ribs)) : .92f) * (.90f + .14f * v); });
    if (fine && spines > .01f)
        for (int j = 1; j < rows; j++)
            for (int i = 0; i < ribs; i++) {
                if (r() > spines) continue;
                const float u = i / (float)ribs;
                const vec3 b = o.at(u, j, 0), d = norm(b - o.c[j] + V(0, 1e-6f, 0));
                for (int k = 0; k < 2; k++) {
                    const vec3 w = norm(d + r.dir() * .8f), z = norm(cross(w, d) + V(1e-4f, 0, 0)) * (o.r[j] * .022f);
                    m.tri(b - z, b + z, b + w * (tmax(R0, R1) * .30f), spine, d);
                }
            }
    return o;
}
static void cactus(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[CC_WHAT], many = (int)v[CC_MANY], ribs = (int)v[CC_RIBS];
    const float T = v[CC_THICK], sp = v[CC_SPINES], fl = v[CC_FLOWERS], S = v[CC_SPREAD];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 73);
    const Dress k = { B, V(.96f, .84f, .36f), A, 12, 1, false, fine ? 1 : 0 };
    if (what == CA_SAGUARO) {
        const vec3 lean = V(r(-.03f, .03f), 0, r(-.03f, .03f));
        const float R = .052f * T;
        const Ribbed o = ribbed(m, { V(0, -.03f, 0), V(0, .5f, 0) + lean * .4f, V(0, 1, 0) + lean }, R * .85f, R, ribs, fine, A, sp, C, r);
        (void)o;
        const int arms = tmin(many - 1, 9);
        for (int i = 0; i < arms; i++) {
            const float y = r(.30f, .56f), X = (.13f + .05f * r()) * S, up = r(.14f, .36f), a = i * GOLD + sd;
            const vec3 d = round_(a), b = V(0, y, 0) + lean * y;
            const vec3 t = b + d * X + UP * (up + .07f);
            ribbed(m, { b, b + d * (X * .62f) + UP * .005f, b + d * X + UP * .07f, b + d * X + UP * (.07f + up * .5f), t }, R * .62f, R * .72f, tmax(5, ribs * 2 / 3), fine, A * r(.92f, 1.04f), sp, C, r);
            if (fl > .02f) for (int j = 0; j < (int)(5 * fl); j++) blossom(m, BL_DAISY, t + round_(j * 1.3f) * (R * .45f) - UP * (R * .15f), norm(UP + round_(j * 1.3f) * .8f), R * .55f, k, r);
        }
        for (int j = 0; j < (int)(8 * fl); j++) blossom(m, BL_DAISY, V(0, 1, 0) + lean + round_(j * .8f) * (R * .6f) - UP * (R * .2f), norm(UP + round_(j * .8f) * .8f), R * .55f, k, r);
    } else if (what == CA_BARREL) {
        const int n = tmin(many, 14);
        for (int i = 0; i < n; i++) {
            const float H = i ? r(.35f, .8f) : 1, R = .46f * H * T * .8f, a = i * GOLD;
            const vec3 p = round_(a) * (i ? .62f * S * sqrtf((float)i) : 0);
            auto P = [&](float u, float t) {
                const float w = 2 * PI * u, y = cosf(PI * t * .94f), e = sqrtf(tmax(0.0f, 1 - y * y)), dip = t < .12f ? .10f * (1 - t / .12f) : 0;
                return p + round_(w) * (R * e * (fine ? .85f + .15f * fabsf(cosf(w * ribs * .5f)) : .95f)) + UP * (H * (.48f + .48f * y - dip));
            };
            net(m, fine ? ribs * 2 : 9, fine ? 14 : 5, true, BODY, P, [&](float u, float t, vec3, vec3) { return A * (fine ? .62f + .44f * fabsf(cosf(PI * u * ribs)) : .9f) * (1.05f - .25f * t); });
            const int rows = n > 5 ? 8 : 11;
            for (int j = 0; j < (fine ? rows : 0); j++)
                for (int g = 0; g < ribs; g++) {
                    if (r() > sp) continue;
                    const vec3 b = P(g / (float)ribs, .05f + .75f * j / rows), d = norm(b - (p + UP * (H * .48f)));
                    for (int s = 0; s < 3; s++) {
                        const vec3 w = norm(d * .7f + r.dir() * .8f), z = norm(cross(w, d) + V(1e-4f, 0, 0)) * (R * .011f);
                        m.tri(b - z, b + z, b + w * (R * .24f), C * r(.85f, 1.1f), d);
                    }
                }
            for (int j = 0; j < (int)((fine ? 9 : 3) * fl); j++) blossom(m, BL_DAISY, p + round_(j * .7f) * (R * .28f) + UP * (H * .94f), norm(UP + round_(j * .7f) * .45f), R * .19f, k, r);
        }
    } else if (what == CA_PEAR) {
        std::function<void(vec3, vec3, vec3, float, int)> pad = [&](vec3 b, vec3 d, vec3 face, float L, int depth) {
            const vec3 z = norm(face - d * dot(face, d)), x = cross(d, z), c = b + d * (L * .5f), col = mix(A, V(.62f, .74f, .40f), depth ? 0 : .25f) * r(.88f, 1.05f);
            pillow(m, c, x * (L * .40f), d * (L * .54f), z * (L * .085f * T), 1, fine ? 12 : 6, fine ? 6 : 3, col);
            if (fine)
                for (int i = 0; i < 20; i++) { // tufts in rows on both sides
                    if (r() > sp) continue;
                    const float e = sqrtf((i / 2 + .5f) / 10.0f) * .86f, a = i / 2 * GOLD, g = i & 1 ? 1.0f : -1.0f;
                    const vec3 o = c + x * (cosf(a) * e * L * .40f) + d * (sinf(a) * e * L * .54f) + z * (g * L * .085f * T * sqrtf(1 - e * e));
                    for (int j = 0; j < 2; j++) m.tri(o - x * (L * .006f), o + x * (L * .006f), o + norm(z * g + r.dir() * .8f) * (L * .10f), C, z * g);
                }
            const int kids = depth ? (r() < .55f ? 3 : 2) : 0;
            for (int i = 0; i < kids; i++) {
                const float a = (i - (kids - 1) * .5f) * .85f + r(-.15f, .15f);
                const vec3 w = norm(d * cosf(a) + x * sinf(a) + UP * .25f);
                pad(c + x * (sinf(a) * L * .36f) + d * (cosf(a) * L * .50f), w, norm(z + x * r(-.7f, .7f) + r.dir() * .25f), L * r(.70f, .86f), depth - 1);
            }
            if (!depth)
                for (int i = 0; i < 4; i++) { // fruit along the edge, some with a flower
                    if (r() > fl || (!fine && i & 1)) continue;
                    const float a = (i - 1.5f) * .55f;
                    const vec3 w = norm(d * cosf(a) + x * sinf(a)), o = c + x * (sinf(a) * L * .40f) + d * (cosf(a) * L * .54f);
                    if (fine) pillow(m, o + w * (L * .06f), x * (L * .050f), w * (L * .085f), z * (L * .050f), 1, 6, 4, i % 2 ? mix(B, V(.62f, .12f, .28f), .6f) : A * .95f);
                    Dress few = k;
                    few.look = 0;
                    if (i % 2 == 0) blossom(m, BL_LOTUS, o + w * (L * .13f), w, L * .19f, few, r);
                }
        };
        const int n = tmin(many, 7);
        for (int i = 0; i < n; i++) {
            const vec3 d = round_(i * GOLD);
            pad(d * (i ? .16f * S * sqrtf((float)i) : 0) - UP * .03f, norm(UP + d * (i ? .35f * S : .05f)), round_(i * GOLD + 1.2f + r(-.5f, .5f)), .34f * r(.85f, 1.05f), n < 4 ? 2 : fine ? 2 : 1);
        }
    } else if (what == CA_ORGAN) {
        const int n = tmin(many, 24);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = sqrtf((i + .2f) / n), H = i ? r(.5f, .97f) : 1, X = .30f * S * e, R = .036f * T;
            const vec3 d = round_(a), t = d * X + UP * H;
            ribbed(m, { d * (X * .3f) - UP * .03f, d * (X * .85f) + UP * (H * .16f), d * X + UP * (H * .5f), t }, R * .8f, R, tmin(ribs, n > 10 ? 9 : 14), fine, A * r(.88f, 1.05f), sp * .6f, C, r);
            if (r() < fl) blossom(m, BL_LOTUS, t, UP, R * 1.2f, k, r);
        }
    } else if (what == CA_ROSETTE) {
        const int n = tmin(many, 14);
        for (int i = 0; i < n; i++) {
            const float R = i ? r(.45f, .8f) : 1, a = i * GOLD;
            const vec3 p = round_(a) * (i ? .82f * S * sqrtf((float)i) : 0);
            const vec3 c = i % 3 == 1 ? mix(A, C, .5f) : A;
            const int l = fine ? tmax(18, 46 - n * 2) : 9;
            for (int j = 0; j < l; j++) {
                const float t = j / (float)l, L = R * lerpf(.28f, .80f, powf(t, .7f)) * T * .9f;
                const vec3 d = round_(j * GOLD + a);
                for (int two = 0; two < (fine ? 2 : 1); two++) petal(m, p + UP * (R * .10f * (1 - t) - (two ? .03f * R : 0)), UP, d, { L, L * .58f, lerpf(.08f, 1.32f, powf(t, .8f)), two ? -.45f : -.25f, two ? -.35f : .30f, .42f, 0 }, 2, fine ? 5 : 2, c * lerpf(1.05f, .82f, t), mix(c, B, .55f), -.04f);
            }
            if (r() < fl) {
                const vec3 w = round_(a + 1);
                const auto s = stalk(m, p, w * (.5f * R), R * 1.5f, .035f * R, .02f * R, fine ? 5 : 3, 4, mix(A, B, .5f));
                for (int j = 0; j < (fine ? 7 : 1); j++) bellAt(m, onLine(s, .62f + .055f * j), norm(round_(j * 2.2f) - UP * .3f), .16f * R, fine ? 6 : 4, B, V(.96f, .80f, .35f));
            }
        }
    } else if (what == CA_ALOE) {
        const int l = fine ? tmax(12, many) : tmax(9, many / 2);
        for (int j = 0; j < l; j++) {
            const float t = (j + .5f) / l, L = .62f * lerpf(.72f, 1.05f, t);
            const vec3 d = round_(j * GOLD);
            const Petal b = { L, .105f * T, lerpf(.10f, 1.15f * tmin(S, 1.2f), t), .30f, .75f, .95f, 0 };
            petal(m, V(0, -.01f, 0) + d * .03f, UP, d, b, 2, fine ? 7 : 3, A * .85f, mix(A, B, .16f));
            Petal u = b;
            u.cup = -.25f, u.open += .04f;
            if (fine) petal(m, V(0, -.03f, 0) + d * .035f, UP, d, u, 2, 7, A * .7f, A * .9f);
            for (int s = 1; s < (fine ? 9 : 0); s++) { // teeth along both edges
                const float e = s / 9.0f, th = b.open + b.curl * e * .5f, w = .5f * b.W * powf(sinf(PI * powf(e * .93f + .05f, .78f)), 1.1f);
                const vec3 c = d * (.03f + L * e * sinf(th)) + UP * (L * e * cosf(th)), z = V(-d.z, 0, d.x), n1 = UP * sinf(th) - d * cosf(th);
                for (int g = -1; g <= 1; g += 2) {
                    if (r() > sp) continue;
                    const vec3 o = c + z * (g * w) + n1 * (w * .75f);
                    m.tri(o - d * .006f, o + d * .006f, o + z * (g * .018f) + n1 * .008f, C, n1);
                }
            }
        }
        for (int i = 0; i < (int)(3 * fl + .5f); i++) {
            const float H = i ? r(.7f, .9f) : 1;
            const auto s = stalk(m, V(0, 0, 0), round_(i * 2.2f + sd) * (.07f + .10f * i), H, .012f, .007f, fine ? 5 : 3, 5, mix(A, B, .35f));
            const int c = fine ? 40 : 10;
            for (int j = 0; j < c; j++) {
                const float t = j / (float)c, w = (.055f - .03f * t) * (fine ? 1 : 1.5f);
                const vec3 b = onLine(s, .60f + .40f * t), d = norm(round_(j * GOLD) - UP * lerpf(1.3f, -1.2f, t));
                hose(m, { b, b + d * w }, { .006f * (fine ? 1 : 2), .0085f * (fine ? 1 : 1.6f), .004f }, fine ? 5 : 3, mix(B, V(.98f, .80f, .30f), clampf(.6f - t, 0, .6f)));
            }
        }
    } else if (what == CA_WHIPS) {
        const int n = many;
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = sqrtf((i + .3f) / n), H = i ? r(.68f, .98f) : 1;
            const vec3 d = round_(a), t = d * (.36f * S * e) + UP * H, mid = d * (.13f * S * e) + UP * (H * .5f) + r.dir() * .02f;
            const std::vector<vec3> l = { d * .02f - UP * .02f, mid, t };
            worm(m, l, { .010f * T, .009f * T, .005f * T }, fine ? 6 : 3, fine ? 12 : 4, mix(A, V(.45f, .40f, .32f), .45f) * r(.85f, 1.1f));
            for (int j = 0; j < (fine ? 26 : 6); j++) {
                const vec3 b = onLine(l, r(.08f, .95f)), w = norm(round_(r(0, 6.28f)) + UP * .4f);
                const float big = .026f * (fine ? 1 : 2);
                sprig(m, b, w, norm(UP + w * .4f), big, big * .32f, A * r(.9f, 1.25f));
                if (fine && r() < sp) m.tri(b + UP * .004f, b - UP * .004f, b - w * .030f, C, UP);
            }
            if (r() > fl) continue;
            for (int j = 0; j < (fine ? 16 : 4); j++) {
                const float s = j / (fine ? 16.0f : 4.0f);
                const vec3 b = t + UP * (.075f * s - .01f), w = norm(round_(j * GOLD) + UP * (.4f + s));
                sprig(m, b, w, norm(w + UP * .3f), .034f * (1.2f - s * .6f) * (fine ? 1 : 1.5f), .009f * (fine ? 1 : 1.8f), B * r(.85f, 1.1f));
            }
        }
    } else { // living stones: two halves with a slit between them
        const int n = tmin(many, 30);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, s = r(.65f, 1), turn = r(0, 3.1f);
            const vec3 p = round_(a) * (.95f * S * sqrtf(i * 1.0f)), x = round_(turn), z = V(-x.z, 0, x.x), c = mix(A, C, r()) * r(.88f, 1.08f);
            for (int g = -1; g <= 1; g += 2) {
                const vec3 o = p + x * (g * .30f * s * T) + UP * (.17f * s);
                net(
                    m, fine ? 14 : 6, fine ? 8 : 4, true, BODY,
                    [&](float u, float t) {
                        const float w = 2 * PI * u, y = cosf(PI * t), e = powf(sinf(PI * t), .6f);
                        return o + x * (cosf(w) * e * .29f * s * T) + z * (sinf(w) * e * .48f * s * T) + UP * (y * .27f * s * (1 - .12f * g * cosf(w) * e));
                    },
                    [&](float, float t, vec3 w, vec3) { return t < .34f ? mix(c, c * .52f, smooth(.45f, .60f, noise(w * 9.0f + V(40, 40, 40), sd))) : c * .85f; });
            }
            if (r() < fl) {
                Dress d = k;
                d.petals = 18;
                blossom(m, BL_DAISY, p + UP * (.47f * s), UP, .55f * s, d, r);
            }
        }
    }
    float hi = 1e-4f;
    if (what == CA_ROSETTE || what == CA_STONES || what == CA_PEAR) // these are as high as they turn out
        for (const Vtx& t : m.v) hi = tmax(hi, t.p[1]);
    else hi = 1;
    sized(m, out, v[CC_TALL] / hi);
}

// ---- on the ground, and in gardens
static const char* const LITTERS[] = { "fallen leaves", "twigs", "pine cones", "stump", "fallen log", "moss", "clover", "pebbles", "driftwood", "pumpkins", "flower bed", "flower pot", "window box", "hanging basket", "wheelbarrow", "nest" };
enum { LT_LEAVES, LT_TWIGS, LT_CONES, LT_STUMP, LT_LOG, LT_MOSS, LT_CLOVER, LT_PEBBLES, LT_DRIFT, LT_PUMPKINS, LT_BED, LT_POT, LT_BOX, LT_BASKET, LT_BARROW, LT_NEST };
enum { LR_WHAT, LR_SIZE, LR_MANY, LR_SPREAD, LR_ROUGH, LR_GROWN, LR_FLOWERS };
static const Knob LITTER[] = {
    { "what", 0, 15, 1, 0, LITTERS },
    { "size, m", .05f, 14, .01f, 0, 0 },
    { "how many", 1, 40, 1, 0, 0 },
    { "spread out", .3f, 2.5f, .01f, 0, 0 },
    { "rough", 0, 1, .01f, "looks", 0 },
    { "moss, leaves", 0, 1, .01f, 0, 0 },
    { "flowers, mushrooms", 0, 1, .01f, 0, 0 },
};
static void toadstool(Mold& m, vec3 p, float H, float R, vec3 cap, vec3 stem, bool fine) {
    turned(m, p, UP, { { -H * .05f, R * .28f, stem }, { H * .72f, R * .20f, stem }, { H * .74f, R * .92f, stem * .75f }, { H * .70f, R, cap }, { H * .86f, R * .80f, cap }, { H * .97f, R * .42f, cap }, { H, 0, cap } }, fine ? 9 : 5);
}
static void posy(Mold& m, vec3 p, float H, float s, int i, const vec3* pal, vec3 G, bool fine, Rng& r, float out) { // one of a mixed bunch
    static const int WHICH[6] = { BL_DAISY, BL_ROSE, BL_STARS, BL_POPPY, BL_FRILL, BL_HIBISCUS };
    const vec3 lean = round_(r(0, 6.28f)) * (H * out);
    const auto l = stalk(m, p, lean, H, s * .10f, s * .07f, 3, fine ? 3 : 1, G * .8f);
    leavesUp(m, l, fine ? 3 : 1, .15f, .75f, { s * 1.5f, s * .7f, .9f, .6f, .2f, .6f, .05f }, false, G * r(.85f, 1.1f), r);
    const vec3 c = pal[i % 3];
    const Dress k = { c, i % 3 == 1 ? V(.98f, .95f, .85f) : V(.96f, .78f, .24f), G, 9, 1, false, fine ? 1 : 0 };
    blossom(m, WHICH[i % 6], l.back(), norm(lastWay(l) + r.dir() * .25f), s * r(.85f, 1.15f), k, r);
}
static void litter(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[LR_WHAT], many = (int)v[LR_MANY];
    const float S = v[LR_SPREAD], rough = v[LR_ROUGH], green = v[LR_GROWN], fl = v[LR_FLOWERS];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2], MOSS = V(.36f, .47f, .16f), LEAF = V(.32f, .50f, .20f), WH = V(1, 1, 1);
    const vec3 pal[3] = { A, B, C };
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 74);
    // moss that lies on whatever looks up
    auto mossy = [&](vec3 c, vec3 p, vec3 n) { return mix(c, MOSS * (.8f + .5f * noise(p * 21.0f + V(30, 30, 30), sd)), smooth(.62f - green * .5f, .86f - green * .5f, noise(p * 4.0f + V(30, 30, 30), sd + 3) * .6f + n.y * .4f) * (green > .01f ? 1.0f : 0.0f)); };
    if (what == LT_LEAVES) {
        const int n = many * (fine ? 7 : 3);
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .5f) / n), L = r(.05f, .085f) * (fine ? 1 : 1.5f), a = i * GOLD;
            const vec3 p = round_(a) * (e * .5f * S) + UP * (r(.002f, .02f + .04f * rough * (1 - e))), c = mix(pal[i % 3], pal[(i + 1) % 3], r(0, .5f)) * r(.75f, 1.08f);
            petal(m, p, norm(UP + r.dir() * (.25f + .5f * rough)), round_(r(0, 6.28f)), { L, L * r(.55f, .85f), 1.45f, r(-.8f, .9f) * (.3f + rough), r(-.5f, .5f), .55f, fine ? .35f * rough : 0 }, fine ? 2 : 1, fine ? 4 : 2, c * .8f, c, .18f);
        }
    } else if (what == LT_TWIGS || what == LT_DRIFT) {
        const bool drift = what == LT_DRIFT;
        const int n = drift ? tmin(many, 6) : many;
        for (int i = 0; i < n; i++) {
            const float a = r(0, 6.28f), L = (drift ? (i ? r(.4f, .75f) : 1) : r(.3f, 1)) * .5f, R = drift ? .055f * r(.7f, 1.1f) * (i ? .7f : 1) : .009f * r(.7f, 1.4f), e = i ? .30f * S * sqrtf(i / (float)n) : 0;
            const vec3 c = round_(i * GOLD) * e + UP * (R * (.9f + (drift ? 1.2f * (i & 1) : r(0, 1.5f)))), d = round_(a), z = V(-d.z, 0, d.x), col = mix(A, B, r()) * r(.85f, 1.05f);
            const std::vector<vec3> l = { c - d * L, c - d * (L * .3f) + z * (L * .14f * rough) + UP * (R * .5f), c + d * (L * .35f) - z * (L * .12f * rough), c + d * L + UP * (drift ? .06f : .01f) };
            worm(m, l, { R, R * .95f, R * .72f, R * .30f }, fine ? (drift ? 10 : 5) : 4, fine ? (drift ? 18 : 6) : 3, [&](float t, float w, vec3 p, vec3 nn) { return mossy(col * (.72f + .45f * noise(V(cosf(w) * 3, t * 4, sinf(w) * 3) + V(20, 20, 20), sd + i)), p, nn); });
            const int k = drift ? 3 : 2;
            for (int j = 0; j < k; j++) {
                const vec3 b = onLine(l, .3f + .22f * j + r(0, .1f)), w = norm(d * .8f + z * (j & 1 ? 1.0f : -1.0f) * r(.5f, 1) + UP * (drift ? r(.1f, 1.1f) : .1f));
                hose(m, { b, b + w * (L * r(.2f, .4f)), b + w * (L * r(.4f, .55f)) + UP * (drift ? .03f : 0) }, { R * .55f, R * .35f, R * .10f }, fine ? 5 : 3, col * .95f);
            }
        }
        if (!drift && green > .02f)
            for (int i = 0; i < (int)(many * 3 * green); i++) {
                const vec3 c = MOSS * r(.8f, 1.3f);
                petal(m, round_(i * GOLD + 1) * (.4f * S * sqrtf(r())) + UP * .008f, UP, round_(r(0, 6.28f)), { .05f, .03f, 1.4f, .3f, .2f, .5f, 0 }, 1, 2, c * .8f, c);
            }
    } else if (what == LT_CONES) {
        for (int i = 0; i < tmin(many, 16); i++) {
            const float e = i ? .30f * S * sqrtf((float)i) : 0, k = i ? r(.7f, 1) : 1;
            const vec3 d = norm(round_(r(0, 6.28f)) + UP * (i % 4 == 3 ? 1.6f : .12f)), c = round_(i * GOLD) * e + UP * (.105f * k), b = c - d * (.13f * k);
            const Axes f = axes(d);
            const int s = fine ? 46 : 12;
            pillow(m, c, f.x * (.065f * k), d * (.13f * k), f.y * (.065f * k), 1, fine ? 8 : 5, fine ? 6 : 4, A * .45f);
            for (int j = 0; j < s; j++) {
                const float t = (j + .5f) / s, w = sinf(PI * clampf(.16f + t * .82f, 0, 1));
                const vec3 o = f.at(j * GOLD);
                petal(m, b + d * (.25f * k * t) + o * (.045f * k * w), d, o, { .085f * k * (.35f + .65f * w), .075f * k * (.4f + .6f * w) * (fine ? 1 : 1.9f), lerpf(1.35f, .35f, t) * (.6f + .5f * rough), .35f, .3f, .15f, 0 }, fine ? 2 : 1, 2, A * .7f, mix(A, B, .55f) * r(.85f, 1.1f));
            }
        }
        for (int i = 0; i < (fine ? (int)(many * 6 * green) : 0); i++) { // needles
            const vec3 p = round_(i * GOLD) * (.75f * S * sqrtf(r())), d = round_(r(0, 6.28f)) * r(.08f, .16f);
            hose(m, { p + UP * .004f, p + d + UP * .008f }, { .0022f }, 3, mix(C, MOSS, r()), false);
        }
    } else if (what == LT_STUMP) {
        const int n = fine ? 48 : 14, rows = fine ? 12 : 4;
        const float R = .30f;
        auto wide = [&](float a, float t) { return R * (1 + .75f * powf(1 - t, 3.5f) * (.55f + .45f * powf(fabsf(sinf(a * 2.5f + sd)), 2)) + .16f * bumpy(round_(a) * 1.2f, 1.6f, sd) + .05f * rough * sinf(a * 19 + 3 * bumpy(V(cosf(a), t * 2, sinf(a)), 1, sd))); };
        auto top = [&](float a) { return .46f + .10f * rough * bumpy(round_(a) * 2.0f, 2, sd + 8) + .05f * cosf(a - 1); };
        net(m, n, rows, true, BODY, [&](float u, float t) { const float a = 2 * PI * u; return round_(a) * wide(a, t) + UP * (top(a) * t - .02f); }, [&](float u, float t, vec3 p, vec3 nn) { return mossy(barkAt(A, t * .6f, 2 * PI * u * 2, sd), p, nn); });
        net(
            m, n, fine ? 10 : 3, true, UP, [&](float u, float t) { const float a = 2 * PI * u; return round_(a) * (wide(a, 1) * (1 - t) * .995f) + UP * (lerpf(top(a), .46f, t) - .02f + .012f * rough * bumpy(round_(a) * (1 - t) * 3.0f, 3, sd)); },
            [&](float u, float t, vec3 p, vec3 nn) { return mossy(t < .09f ? A * .7f : mix(B, B * .72f, .5f + .5f * sinf(t * 58 + 2 * bumpy(round_(6.283f * u), 1, sd))), p, nn); });
        for (int i = 0; i < tmin(5 + many / 4, 9); i++) {
            const float a = i * 2 * PI / 6 + r(-.3f, .3f), L = r(.45f, .75f);
            const vec3 d = round_(a), z = round_(a + r(-.5f, .5f));
            worm(m, { d * (R * .9f) + UP * .12f, d * (R + L * .35f) + UP * .035f, d * R + z * L - UP * .05f }, { .085f, .055f, .02f }, fine ? 8 : 4, fine ? 8 : 3, [&](float t, float w, vec3 p, vec3 nn) { return mossy(barkAt(A, t, w, sd + i), p, nn); });
        }
        for (int i = 0; i < (int)(many * fl); i++) { // shelves up its side, and some at its foot
            const float a = (i % 2 ? 1.2f : 3.9f) + r(-.6f, .6f), y = r(.10f, .38f), k = r(.05f, .10f);
            const vec3 d = round_(a), c = d * (wide(a, y / .46f) * .97f) + UP * y;
            if (i % 3 == 2) toadstool(m, d * (R + r(.18f, .4f)), r(.09f, .16f), r(.03f, .05f), C, mix(C, WH, .7f), fine);
            else
                for (int side = 0; side < 2; side++)
                    net(
                        m, fine ? 10 : 5, fine ? 4 : 2, false, side ? -UP : UP,
                        [&](float u, float t) {
                            const float w = a + (u - .5f) * 3.0f;
                            return c + round_(w) * (k * t * (1 + .10f * sinf(u * 17))) + UP * (side ? .0f : k * .28f * (1 - t * t));
                        },
                        [&](float, float t, vec3, vec3) { return side ? mix(C, WH, .7f) : mix(C * .7f, mix(C, WH, .55f), smooth(.55f, 1, t)); });
        }
    } else if (what == LT_LOG) {
        const float R = .115f;
        const int n = fine ? 26 : 9;
        const std::vector<vec3> l = { V(-.5f, R * .82f, .01f), V(-.18f, R * .80f, -.02f), V(.18f, R * .84f, .02f), V(.5f, R * .72f, -.01f) };
        auto skin = [&](float t, float a) { return R * lerpf(1.06f, .80f, t) * (1 + .22f * rough * bumpy(V(cosf(a) * 1.3f, t * 5, sinf(a) * 1.3f), 1.2f, sd) + .035f * rough * sinf(a * 15 + 4 * bumpy(V(cosf(a), t * 3, sinf(a)), 1, sd + 2))); };
        auto P = [&](float a, float t, float k) { return onLine(l, t) + (UP * sinf(a) + V(0, 0, 1) * cosf(a)) * (skin(t, a) * k); };
        net(m, n, fine ? 34 : 9, true, BODY, [&](float u, float t) { return P(2 * PI * u, t, 1) + V((t < .01f ? -1 : t > .99f ? 1 : 0) * .02f * rough * sinf(u * 31), 0, 0); }, [&](float u, float t, vec3 p, vec3 nn) { return mossy(barkAt(A, t * 1.5f, 2 * PI * u * 2, sd), p, nn); });
        for (int two = 0; two < 2; two++) { // rotten hollow at one end, sawn or broken at the other
            const vec3 d = V(two ? 1.0f : -1.0f, 0, 0);
            const float t = two ? 1.0f : 0.0f;
            net(
                m, n, fine ? 8 : 3, true, d,
                [&](float u, float k) {
                    const float in = two ? 0 : .30f * smooth(.22f, .45f, k);
                    return P(2 * PI * u, t, two ? 1 - k : k < .22f ? 1 - k : k < .45f ? .78f : .78f * (1 - (k - .45f) / .55f)) + d * (.02f * rough * sinf(u * 31) * (1 - k)) - d * in;
                },
                [&](float, float k, vec3, vec3) { return two ? mix(B, B * .72f, .5f + .5f * sinf(k * 44)) : k < .24f ? B * .85f : B * .22f; });
        }
        for (int i = 0; i < 3; i++) { // stubs of branches
            const float t = .22f + .24f * i, a = .5f + r(0, 2.2f);
            const vec3 b = P(a, t, .9f), d = norm(b - onLine(l, t) + V(r(-.05f, .08f), 0, 0));
            hose(m, { b, b + d * r(.05f, .12f) }, { .026f, .018f }, fine ? 7 : 4, A * .8f);
        }
        for (int i = 0; i < (int)(many * fl); i++) {
            const float t = r(.08f, .92f), a = r(.7f, 2.4f), k = r(.5f, 1);
            if (i % 3) toadstool(m, P(a, t, .97f), .07f * k, .028f * k, C, mix(C, WH, .7f), fine);
            else toadstool(m, V(r(-.45f, .45f), 0, (i & 1 ? 1 : -1) * r(.15f, .22f)), .08f * k, .03f * k, C, mix(C, WH, .7f), fine);
        }
        for (int i = 0; i < (int)(6 * green); i++) { // ferns that took root
            const vec3 b = i & 1 ? P(1.57f + r(-.5f, .5f), r(.1f, .9f), .95f) : V(r(-.45f, .45f), 0, (r() < .5f ? 1 : -1) * r(.12f, .17f));
            for (int j = 0; j < (fine ? 7 : 4); j++) {
                const float L = r(.09f, .16f);
                petal(m, b, UP, round_(j * GOLD + i), { L, L * .24f, .55f, 1.2f, .1f, .8f, fine ? .8f : 0 }, fine ? 2 : 1, fine ? 7 : 2, LEAF * .75f, LEAF * r(.95f, 1.2f), .1f);
            }
        }
    } else if (what == LT_MOSS) {
        for (int i = 0; i < tmin(many, 14); i++) {
            const float R = (i ? r(.10f, .22f) : .27f), e = i ? .20f * S * sqrtf((float)i) : 0;
            const vec3 c = round_(i * GOLD) * e, col = mix(A, B, r());
            auto P = [&](vec3 d) { return c + V(d.x, d.y * .62f, d.z) * (R * (1 + .30f * bumpy(d, 1.5f, sd + i))); };
            net(m, fine ? 22 : 8, fine ? 9 : 4, true, BODY, [&](float u, float t) { return P(V(sinf(t * 1.6f) * cosf(2 * PI * u), cosf(t * 1.6f), sinf(t * 1.6f) * sinf(2 * PI * u))); }, [&](float, float t, vec3 p, vec3) { return col * (.58f + .5f * noise(p * 55.0f + V(50, 50, 50), sd)) * (1.05f - .3f * t); });
            const int f = (int)((fine ? 260 : 14) * (.4f + rough) * R / .2f);
            for (int j = 0; j < f; j++) {
                vec3 d = r.dir();
                d.y = fabsf(d.y);
                const float big = fine ? .017f : .045f;
                sprig(m, P(d) - d * .004f, norm(d + r.dir() * .7f), norm(d + UP * .2f), big, big * .24f, col * r(.85f, 1.3f));
            }
            for (int j = 0; j < (fine ? (int)(16 * fl) : 0); j++) { // on red threads
                const vec3 d = norm(V(r(-.7f, .7f), 1, r(-.7f, .7f))), b = P(d), t = b + UP * r(.04f, .08f) + r.dir() * .012f;
                hose(m, { b, t }, { .0016f }, 3, C, false);
                orb(m, t, .0055f, 5, 4, [&](vec3) { return mix(C, A, .4f); });
            }
        }
    } else if (what == LT_CLOVER) {
        const int n = fine ? many * 5 : many * 5 / 4 + 1;
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .5f) / n), H = r(.05f, .11f), L = r(.030f, .046f) * (fine ? 1 : 2.0f), turn = r(0, 6.28f);
            const vec3 p = round_(i * GOLD) * (.5f * S * e), t = p + UP * H + r.dir() * .015f, c = A * r(.78f, 1.12f);
            hose(m, { p, t }, { .0022f }, 3, c * .8f, false);
            const int lobes = i % 23 == 11 ? 4 : 3; // look long enough and there is one with four
            for (int j = 0; j < lobes; j++) petal(m, t, norm(UP + r.dir() * .15f), round_(turn + j * 2 * PI / lobes), { L, L * 1.0f, 1.25f, .2f, .2f, .02f, 0 }, fine ? 2 : 1, fine ? 3 : 2, c * .75f, c, -.18f);
        }
        const Dress k = { B, C, A, 6, 1, false, fine ? 1 : 0 };
        for (int i = 0; i < (int)(many * fl * (fine ? 1 : .6f)); i++) {
            const vec3 p = round_(i * GOLD + 1.3f) * (.48f * S * sqrtf((i + .5f) / (many * fl + .5f)));
            const auto l = stalk(m, p, r.dir() * .02f, r(.12f, .17f), .003f, .002f, 3, 2, A * .9f);
            blossom(m, BL_STARS, l.back(), UP, .026f * (fine ? 1 : 1.3f), k, r);
        }
    } else if (what == LT_PEBBLES) {
        for (int i = 0; i < many; i++) {
            const float R = i % 5 ? r(.02f, .055f) : r(.06f, .10f), a = i * GOLD, tw = r(0, 6.28f);
            const vec3 p = round_(a) * (.42f * S * sqrtf((i + .3f) / many)), x = round_(tw), z = V(-x.z, 0, x.x), c = mix(pal[i % 3], pal[(i + 1) % 3], r(0, .4f)) * r(.85f, 1.08f);
            const float lx = R * r(.9f, 1.35f), lz = R * r(.7f, 1), ly = R * r(.45f, .75f), line = r();
            net(m, fine ? 14 : 6, fine ? 8 : 4, true, BODY, [&](float u, float t) { const vec3 d = V(sinf(PI * t) * cosf(2 * PI * u), cosf(PI * t), sinf(PI * t) * sinf(2 * PI * u)); return p + UP * (ly * .75f) + (x * (d.x * lx) + z * (d.z * lz) + UP * (d.y * ly)) * (1 + .35f * rough * bumpy(d, 1.3f, sd + i)); }, [&](float, float, vec3 w, vec3 nn) { return mossy(line < .3f && fabsf(dot(w - p, x) + dot(w - p, UP) * .5f - R * .1f) < R * .10f ? mix(c, WH, .6f) : c * (.88f + .2f * noise(w * 60.0f + V(50, 50, 50), sd)), w, nn); });
        }
    } else if (what == LT_PUMPKINS) {
        const int n = tmin(many, 7);
        std::vector<vec3> vine;
        for (int i = 0; i < n; i++) {
            const float R = i ? r(.12f, .20f) : .24f, tw = r(0, 6.28f);
            const vec3 p = round_(i * GOLD) * (i ? .30f * S * sqrtf((float)i) + .08f : 0), c = i % 4 == 2 ? mix(A, C, .75f) : A * r(.88f, 1.06f);
            vine.push_back(p + round_(tw) * R + UP * .02f);
            net(
                m, fine ? 50 : 15, fine ? 14 : 6, true, BODY,
                [&](float u, float t) {
                    const float w = 2 * PI * u, y = cosf(PI * t), e = powf(sinf(PI * t), .8f), rib = 1 - .16f * powf(fabsf(cosf(w * 5)), 6) * e;
                    return p + round_(w + tw) * (R * e * rib) + UP * (R * (.76f + .74f * y - .26f * powf(fabsf(y), 9) * y));
                },
                [&](float u, float t, vec3, vec3) { return c * (1.05f - .42f * powf(fabsf(cosf(2 * PI * u * 5)), 5)) * (1.02f - .22f * t); });
            const vec3 b = p + UP * (R * 1.18f), d = round_(tw + 1);
            hose(m, { b, b + UP * (R * .22f) + d * (R * .04f), b + UP * (R * .38f) + d * (R * .22f) }, { R * .13f, R * .075f, R * .085f }, fine ? 6 : 4, mix(LEAF, V(.55f, .48f, .30f), .5f));
        }
        const int c = (int)((fine ? 26 : 8) * green);
        for (int i = 0; i < c; i++) {
            const vec3 p = round_(i * GOLD + .7f) * (.50f * S * sqrtf((i + 1.0f) / c)), t = p + UP * r(.10f, .20f);
            hose(m, { p, t }, { .006f }, 3, LEAF * .9f, false);
            const float L = r(.13f, .20f);
            for (int j = 0; j < 5; j++) petal(m, t, UP, round_(j * 1.12f + i), { L * (j == 2 ? 1 : .8f), L * .72f, 1.25f, .5f, .12f, .55f, fine ? .2f : 0 }, fine ? 2 : 1, fine ? 3 : 2, LEAF * .72f, LEAF * r(.9f, 1.15f), .15f);
        }
        if (fine && green > .1f && vine.size() > 1) hose(m, curve(vine, 5), { .009f }, 5, LEAF * .85f, false);
    } else if (what == LT_BED) {
        const float X = .5f, Z = .30f;
        net(m, fine ? 36 : 12, fine ? 6 : 2, true, UP, [&](float u, float t) { return V(cosf(2 * PI * u) * X, 0, sinf(2 * PI * u) * Z) * (1 - t) + UP * (.05f * t + (fine ? .012f * bumpy(V(u * 9, t * 5, 0), 2, sd) : 0)); }, [&](float u, float t, vec3, vec3) { return V(.30f, .22f, .15f) * (.75f + .5f * spot((int)(u * 36), (int)(t * 6), 2, sd)); });
        const int stones = fine ? 34 : 14;
        for (int i = 0; i < stones; i++) {
            const float a = (i + r(-.2f, .2f)) * 2 * PI / stones, R = (fine ? .040f : .062f) * r(.85f, 1.15f);
            const vec3 p = V(cosf(a) * (X + .01f), R * .55f, sinf(a) * (Z + .01f)), x = norm(V(-sinf(a) * X, 0, cosf(a) * Z));
            pillow(m, p, x * (R * 1.2f), UP * (R * .8f), V(-x.z, 0, x.x) * R, .75f, fine ? 9 : 5, fine ? 6 : 3, V(.60f, .58f, .54f) * r(.8f, 1.08f));
        }
        const int n = (int)((fine ? 1 : .42f) * tmax(4, (int)(many * 1.4f * (.3f + .7f * fl))));
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .4f) / n), a = i * GOLD;
            posy(m, V(cosf(a) * X * .88f * e, .04f, sinf(a) * Z * .86f * e), lerpf(.30f, .13f, e) * r(.85f, 1.15f), .042f * (fine ? 1 : 1.35f), i / 3 + (int)(e * 3), pal, LEAF, fine, r, .16f);
        }
    } else if (what == LT_BARROW) {
        const vec3 wood = V(.50f, .36f, .24f), iron = V(.32f, .31f, .30f);
        const float X = .20f, Z0 = -.30f, Z1 = .20f, H = .26f, D = .17f;
        auto side = [&](vec3 a, vec3 b, vec3 c, vec3 d, vec3 o) { // planks, with a bit of thickness
            for (int j = 0; j < 3; j++) {
                const float t0 = j / 3.0f + .012f, t1 = (j + 1) / 3.0f - .012f;
                const vec3 p0 = mix(a, d, t0), p1 = mix(b, c, t0), p2 = mix(b, c, t1), p3 = mix(a, d, t1), k = wood * r(.8f, 1.1f);
                m.quad(p0, p1, p2, p3, k, o);
                m.quad(p0 - o * .02f, p1 - o * .02f, p2 - o * .02f, p3 - o * .02f, k * .7f, -o);
                if (j == 2) m.quad(p3, p2, p2 - o * .02f, p3 - o * .02f, k * 1.1f, UP);
            }
        };
        const vec3 a0 = V(-X * .7f, H, Z0 * .7f), a1 = V(X * .7f, H, Z0 * .7f), a2 = V(X * .7f, H, Z1), a3 = V(-X * .7f, H, Z1), b0 = V(-X, H + D, Z0), b1 = V(X, H + D, Z0), b2 = V(X, H + D, Z1 + .05f), b3 = V(-X, H + D, Z1 + .05f);
        side(a0, a1, b1, b0, norm(V(0, -.4f, -1)));
        side(a2, a3, b3, b2, norm(V(0, -.2f, 1)));
        side(a1, a2, b2, b1, norm(V(1, -.3f, 0)));
        side(a3, a0, b0, b3, norm(V(-1, -.3f, 0)));
        m.quad(a0, a1, a2, a3, wood * .6f, -UP);
        m.quad(mix(a0, b0, .8f), mix(a1, b1, .8f), mix(a2, b2, .8f), mix(a3, b3, .8f), V(.28f, .20f, .14f), UP);
        for (int g = -1; g <= 1; g += 2) {
            hose(m, { V(g * .05f, .15f, -.44f), V(g * .13f, H - .02f, -.05f), V(g * .20f, H + .06f, .52f) }, { .017f }, fine ? 7 : 4, wood * .9f);
            hose(m, { V(g * .14f, H, .12f), V(g * .17f, 0, .19f) }, { .016f }, fine ? 6 : 4, wood * .8f);
        }
        donut(m, V(0, .15f, -.44f), UP, V(0, 0, 1), .135f, .017f, fine ? 26 : 10, fine ? 7 : 4, [&](vec3) { return iron; });
        for (int j = 0; j < 6; j++) hose(m, { V(0, .15f, -.44f), V(0, .15f + .13f * cosf(j * PI / 3), -.44f + .13f * sinf(j * PI / 3)) }, { .009f }, 4, wood * .8f, false);
        hose(m, { V(-.06f, .15f, -.44f), V(.06f, .15f, -.44f) }, { .016f }, 6, iron);
        const int n = (int)((fine ? 1 : .5f) * tmax(4, (int)(many * (.3f + .7f * fl))));
        for (int i = 0; i < n; i++) {
            const vec3 p = V(r(-1, 1) * X * .82f, H + D * .78f, lerpf(Z0 * .82f, Z1 * .9f, (i + r()) / n));
            posy(m, p, r(.10f, .20f), .040f * (fine ? 1 : 1.35f), i, pal, LEAF, fine, r, .25f);
        }
    } else if (what == LT_NEST) {
        const int n = fine ? 210 : 46;
        for (int i = 0; i < n; i++) { // twigs laid round and round
            const float a = r(0, 6.28f), t = r(), R = lerpf(.24f, .42f, sqrtf(t)) + .03f * bumpy(round_(a), 2, sd), y = .02f + .22f * sinf(PI * .5f * smooth(.24f, .40f, R)) * r(.2f, 1), arc = r(.4f, .9f);
            const vec3 p0 = round_(a) * R + UP * y, p2 = round_(a + arc) * (R + r(-.04f, .05f)) + UP * tmax(.012f, y + r(-.05f, .07f)), p1 = round_(a + arc * .5f) * (R * 1.03f) + UP * (y + .01f);
            hose(m, { p0, p1, p2 }, { .0055f * (fine ? 1 : 2) }, 3, mix(A, B, r()) * r(.7f, 1.1f), false);
        }
        net(m, fine ? 24 : 10, fine ? 6 : 3, true, UP, [&](float u, float t) { return round_(2 * PI * u) * (.32f * (1 - t)) + UP * (.03f + .16f * (1 - t) * (1 - t)); }, [&](float u, float t, vec3, vec3) { return A * (.42f + .3f * spot((int)(u * 24), (int)(t * 6), 1, sd)); });
        for (int i = 0; i < tmin(many, 7); i++) {
            const vec3 d = round_(i * 2.2f), p = d * (i ? .105f : .03f) + UP * (.10f + .01f * i), x = norm(round_(i * 1.7f) + UP * .3f);
            const Axes f = axes(x);
            net(m, fine ? 16 : 7, fine ? 10 : 5, true, BODY, [&](float u, float t) { const float y = cosf(PI * t), e = sinf(PI * t) * (1 - .14f * y); return p + x * (y * .088f) + f.at(2 * PI * u) * (e * .064f); }, [&](float, float, vec3 w, vec3) { return noise(w * 70.0f + V(30, 30, 30), sd) > .72f ? C * .45f : C; });
        }
        for (int i = 0; i < (int)(18 * green); i++) {
            const vec3 p = round_(i * GOLD) * r(.30f, .43f) + UP * r(.08f, .24f), c = LEAF * r(.7f, 1.1f);
            petal(m, p, UP, round_(r(0, 6.28f)), { .09f, .05f, 1.1f, .6f, .2f, .6f, 0 }, 1, 2, c * .8f, c);
        }
    } else { // in a pot, a window box or a hanging basket
        const bool box = what == LT_BOX, basket = what == LT_BASKET;
        const vec3 clay = basket ? V(.40f, .30f, .20f) : box ? V(.44f, .32f, .22f) : V(.70f, .38f, .26f), soil = V(.24f, .17f, .12f);
        float R = .26f, H = .36f;
        if (box) {
            R = .5f, H = .19f;
            brick(m, V(0, H * .5f, 0), V(.5f, 0, 0), V(0, H * .5f, 0), V(0, 0, .11f), clay);
            for (int j = 0; j < 2; j++) brick(m, V(0, H * (j ? .96f : .10f), 0), V(.515f, 0, 0), V(0, .012f, 0), V(0, 0, .122f), clay * .85f);
            m.quad(V(-.48f, H * 1.03f, -.095f), V(.48f, H * 1.03f, -.095f), V(.48f, H * 1.03f, .095f), V(-.48f, H * 1.03f, .095f), soil, UP);
        } else if (basket) {
            H = .24f;
            net(m, fine ? 26 : 10, fine ? 9 : 4, true, BODY, [&](float u, float t) { return round_(2 * PI * u) * (R * sinf(PI * .5f * t)) + UP * (H - H * cosf(PI * .5f * t)); }, [&](float u, float t, vec3, vec3) { return clay * (.6f + .6f * spot((int)(u * 26), (int)(t * 9), 1, sd)); });
            for (int j = 0; j < 3; j++) hose(m, { round_(j * 2.094f) * R + UP * H, UP * (H + .62f) }, { .004f }, 3, V(.34f, .34f, .34f), false);
            donut(m, UP * (H + .65f), V(1, 0, 0), UP, .022f, .005f, 10, 4, [&](vec3) { return V(.34f, .34f, .34f); });
            disc(m, UP * H, axes(UP), R * .98f, .02f, fine ? 14 : 6, soil, soil * .8f);
        } else {
            turned(m, V(0, 0, 0), UP, { { 0, R * .66f, clay * .85f }, { H * .80f, R * .92f, clay }, { H * .80f, R * 1.06f, clay * .95f }, { H, R * 1.10f, clay * 1.05f }, { H, R * .96f, clay * 1.08f }, { H * .90f, R * .94f, soil }, { H * .92f, 0, soil } }, fine ? 28 : 10);
        }
        const int n = (int)((fine ? 1 : .5f) * tmax(3, (int)(many * (.3f + .7f * fl))));
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .3f) / n), a = i * GOLD;
            const vec3 p = box ? V(lerpf(-.45f, .45f, (i + .5f) / n), H, r(-.07f, .07f)) : round_(a) * (R * .82f * e) + UP * (H * (basket ? 1.0f : .92f));
            posy(m, p, (box ? r(.14f, .26f) : lerpf(.36f, .18f, e) * r(.85f, 1.1f)), .052f * (fine ? 1 : 1.3f), i, pal, LEAF, fine, r, .10f + .45f * e);
        }
        for (int i = 0; i < (int)((fine ? 13 : 6) * green); i++) { // what hangs over the edge
            const float a = i * GOLD, L = r(.10f, H * .92f + (basket ? .25f : 0));
            const vec3 o = box ? V(lerpf(-.48f, .48f, r()), H, (i % 4 ? -1 : 1) * .10f) : round_(a) * (R * 1.0f) + UP * H, d = box ? V(0, 0, o.z > 0 ? 1.0f : -1.0f) : round_(a), t = o + d * .07f - UP * (basket ? tmin(L, H * .95f) : L);
            const std::vector<vec3> l = { o - d * .03f, o + d * .055f + UP * .01f, t };
            hose(m, l, { .004f, .002f }, 3, LEAF * .8f, false);
            for (int j = 0; j < (fine ? 15 : 4); j++) {
                const vec3 w = norm(r.dir() + d * .7f - UP * .3f);
                const bool blooms = j % 5 == 4;
                sprig(m, onLine(l, r(.15f, 1)), w, norm(d + UP * .5f), .046f * (fine ? 1 : 1.7f), .017f * (fine ? 1 : 1.7f), (blooms ? pal[i % 3] : LEAF * r(.8f, 1.2f)));
            }
        }
    }
    putDown(m, out, v[LR_SIZE], sd);
}
