// growreef.h - what grows under water and stays where it is: corals, sponges, shells, weeds. Included by growdeep.h, whose tools it uses.
#pragma once

static const char* const CORALS[] = { "brain coral", "staghorn", "table", "sea fan", "tube sponges", "barrel sponge", "anemone", "starfish", "sea urchins", "giant clam", "plates", "shells", "rock with coral", "soft coral", "sea pens" };
enum { CO_BRAIN, CO_STAG, CO_TABLE, CO_FAN, CO_TUBES, CO_BARREL, CO_ANEMONE, CO_STAR, CO_URCHIN, CO_CLAM, CO_PLATES, CO_SHELLS, CO_BOMMIE, CO_SOFT, CO_PENS };
enum { CR_WHAT, CR_SIZE, CR_MANY, CR_THICK, CR_SPREAD, CR_ROUGH, CR_GLOW };
static const Knob CORAL[] = {
    { "what", 0, 14, 1, 0, CORALS },
    { "size, m", .05f, 12, .01f, 0, 0 },
    { "how many", 1, 40, 1, 0, 0 },
    { "thick", .3f, 3, .01f, 0, 0 },
    { "spread out", .2f, 2, .01f, 0, 0 },
    { "rough", 0, 1, .01f, "looks", 0 },
    { "glows", 0, 1, 1, 0, NOYES },
};
static void brainAt(Mold& m, vec3 c, float R, int n, float rough, u32 seed, vec3 a, vec3 b) {
    auto groove = [&](vec3 d) { return sinf((noise(d * 2.3f + V(30, 30, 30), seed) * 9 + noise(d * 5.1f + V(60, 60, 60), seed + 1) * 3) * 6.283f); };
    net(
        m, n, tmax(4, n / 2), true, BODY,
        [&](float u, float v) {
            const float t = v * PI * .56f;
            const vec3 d = V(sinf(t) * cosf(2 * PI * u), cosf(t), sinf(t) * sinf(2 * PI * u));
            return c + V(d.x, d.y * .82f, d.z) * (R * (1 + .25f * bumpy(d, 1.1f, seed + 4) + rough * .025f * groove(d)));
        },
        [&](float, float, vec3 p, vec3) { return mix(b, a, smooth(-.5f, .5f, groove(norm(p - c + V(0, 1e-5f, 0))))); });
}
struct Twigs { // how a coral divides
    int n, rows;
    float up;
    bool flat;
    vec3 a, b;
};
static void branches(Mold& m, vec3 p, vec3 d, float L, float R, int depth, const Twigs& k, Rng& r) {
    const vec3 e = p + norm(d + (k.flat ? V(r(-.2f, .2f), 0, 0) : r.dir() * .22f) + UP * (k.up * .3f)) * L;
    const vec3 mid = (p + e) * .5f + (k.flat ? V(r(-.1f, .1f), 0, 0) : r.dir() * .10f) * L;
    worm(m, { p, mid, e }, { R, R * .86f, R * (depth ? .74f : .45f) }, k.n, k.rows, [&](float t, float, vec3, vec3) { return depth ? k.a : mix(k.a, k.b, smooth(.2f, 1, t)); });
    if (!depth) {
        orb(m, e, R * .46f, tmax(4, k.n), 4, [&](vec3) { return k.b; });
        return;
    }
    const int c = r() < .35f ? 3 : 2;
    const float turn = r(0, 6.28f);
    const vec3 x = norm(cross(d, fabsf(d.y) < .9f ? UP : V(1, 0, 0))), y = cross(d, x);
    for (int i = 0; i < c; i++) {
        const float w = turn + i * 2 * PI / c;
        const vec3 s = k.flat ? V((i - (c - 1) * .5f) * 1.5f, 0, r(-.12f, .12f)) : x * cosf(w) + y * sinf(w);
        branches(m, e - norm(d) * (R * .3f), norm(d + s * r(.45f, .85f)), L * r(.68f, .92f), R * .74f, depth - 1, k, r);
    }
}
static void starAt(Mold& m, vec3 c, float turn, float R, int arms, float fat, bool fine, vec3 a, vec3 b, u32 seed) { // lies on the ground
    net(
        m, arms * (fine ? 12 : 4), fine ? 8 : 3, true, UP,
        [&](float u, float v) {
            const float w = 2 * PI * u, k = powf(.5f + .5f * cosf(w * arms), 1.6f), e = R * lerpf(.30f * fat, 1, k) * (1 - v), q = 1 - (1 - v) * (1 - v);
            const float bend = .16f * k * (1 - v) * sinf((int)(u * arms + .5f) % arms * 2.4f + seed);
            return c + round_(w + turn + bend) * e + UP * (R * .17f * fat * sqrtf(q) * (.55f + .45f * (1 - k * (1 - v))));
        },
        [&](float u, float v, vec3 p, vec3) { return mix(a, b, smooth(.56f, .68f, noise(p * (22 / R) + V(50, 50, 50), seed) * .7f + .35f * powf(.5f + .5f * cosf(2 * PI * u * arms), 9) * (1 - v * .5f))); });
}
static void snail(Mold& m, float R, float tall, float turns, bool fine, vec3 a, vec3 b, float stripes, u32 seed, bool flat) { // a shell that winds round. flat: like a nautilus, its mouth toward -z
    const int rows = fine ? 72 : 18, n = fine ? 12 : 6;
    const float g = flat ? .20f : .13f;
    struct Ring {
        vec3 c, o, s;
        float r;
    };
    auto at = [&](float t) { // the middle of its tube, away from the axis, and across
        const float back = (1 - t) * turns * 2 * PI, k = expf(-back * g), w = -PI * .5f - back;
        Ring q;
        if (flat) {
            q.o = V(0, -cosf(back) * .75f - sinf(back) * .66f, -sinf(back) * -.75f - cosf(back) * .66f);
            q.o = norm(q.o);
            q.s = V(1, 0, 0), q.r = R * k * .46f;
            q.c = V(0, R, 0) + q.o * (R * k * .62f);
        } else {
            q.o = round_(w), q.s = UP, q.r = R * k * .40f;
            q.c = q.o * (R * k * .55f) + UP * (tall * (1 - k) + q.r * .9f);
        }
        return q;
    };
    net(
        m, n, rows, true, BODY,
        [&](float u, float v) {
            const Ring q = at(v);
            const float e = 2 * PI * u, rib = 1 + (flat ? .012f : .07f) * sinf((1 - v) * turns * 56), k = q.r * rib * (v < .01f ? 0 : 1) * (v > .97f ? 1.10f : 1);
            return q.c + (q.o * (cosf(e) * 1.05f) + q.s * (sinf(e) * (flat ? .95f : 1.25f))) * k;
        },
        [&](float u, float v, vec3, vec3) {
            const float w = v * turns * stripes + .15f * sinf(2 * PI * u * 2 + seed), top = flat ? smooth(-.5f, .1f, cosf(2 * PI * u)) * smooth(.995f, .80f, v) : 1;
            return v > .985f ? mix(b, V(1, .9f, .85f), .5f) : mix(a, b, smooth(.42f, .62f, .5f + .5f * sinf(w * 6.283f)) * top);
        });
    const Ring q = at(1);
    const vec3 to = norm(cross(q.s, q.o)), look = dot(to, q.c - at(.98f).c) > 0 ? to : -to;
    for (int i = 0; i < n; i++) { // it is dark in there
        const float e0 = 2 * PI * i / n, e1 = 2 * PI * (i + 1) / n;
        m.tri(q.c, q.c + (q.o * cosf(e0) + q.s * sinf(e0)) * q.r, q.c + (q.o * cosf(e1) + q.s * sinf(e1)) * q.r, mix(b, V(.35f, .15f, .15f), .6f) * .6f, look);
    }
}
static void tubeAt(Mold& m, vec3 p, vec3 d, float L, float R, int n, int rows, float rough, vec3 c, vec3 in, u32 seed, vec3 bend) { // open at the top
    worm(m, { p, p + d * (L * .5f) + bend, p + d * L }, { R * .72f, R * .95f, R, R * 1.05f }, n, rows, [&](float t, float a, vec3 k, vec3) { return mix(c * .7f, c, t) * (1 - rough * .35f * noise(k * (1.8f / R) + V(40, 40, 40), seed) + .10f * rough * sinf(a * 8)); });
    turned(m, p + d * L, d, { { 0, R * 1.05f, c * 1.15f }, { R * .10f, R * .95f, c * 1.15f }, { R * .02f, R * .72f, in * .6f }, { -R * .9f, R * .55f, in * .25f }, { -R * .9f, 0, in * .2f } }, n);
}
static void coral(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[CR_WHAT], many = (int)v[CR_MANY];
    const float T = v[CR_THICK], S = v[CR_SPREAD], rough = v[CR_ROUGH];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2], WH = V(1, 1, 1);
    const u32 sd = q.seed;
    const bool lit = v[CR_GLOW] > .5f;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 92);
    if (what == CO_BRAIN) {
        for (int i = 0; i < tmin(many, 9); i++) {
            const float a = i * GOLD + sd, d = i ? (.34f + .12f * i) * S : 0, R = i ? r(.16f, .32f) * T : .5f;
            brainAt(m, V(cosf(a) * d, 0, sinf(a) * d), R, fine ? (i ? 28 : tmax(44, 96 - many * 8)) : i ? 8 : 20, rough + .2f, sd + i * 11, mix(A, C, i ? r(0, .7f) : 0), B);
        }
    } else if (what == CO_STAG) {
        const int n = tmin(many, 16);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = sqrtf((i + .2f) / n);
            Rng own(sd + i, 96);
            m.glow = lit;
            branches(m, V(cosf(a) * e * .16f * S, 0, sinf(a) * e * .16f * S), norm(round_(a) * (e * 1.1f * S) + UP), .20f * own(.8f, 1.2f), .032f * T, fine ? (n > 9 ? 2 : 3) : n > 9 ? 1 : 2, { fine ? 6 : 3, fine ? 4 : 1, .6f, false, mix(A, C, own(0, .3f)), B }, own);
        }
        m.glow = false;
        plate(m, .22f * S, .05f, fine ? 16 : 6, sd, A * .7f, A * .5f);
    } else if (what == CO_TABLE || what == CO_PLATES) {
        const bool table = what == CO_TABLE;
        const int n = tmin(many, table ? 5 : 12);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD + sd, k = table ? (i ? r(.45f, .7f) : 1) : r(.6f, 1) * (1 - .5f * i / n), h = table ? (i ? r(.14f, .34f) : .42f) : .06f + .55f * i / n, x = i ? (table ? .42f : .15f) * S : 0, R = .5f * k;
            const vec3 c = V(cosf(a) * x, 0, sinf(a) * x);
            const u32 own = sd + i * 5;
            if (table) worm(m, { c * .8f, c + UP * (h * .5f), c + UP * h }, { .10f * k * T, .06f * k * T, .13f * k * T }, fine ? 10 : 5, 5, A * .6f);
            auto P = [&](float u, float t, float lift) {
                const vec3 d = round_(2 * PI * u);
                const float e = R * t * (1 + .35f * bumpy(d, 1.4f, own)), wave = table ? 0 : .07f * sinf(2 * PI * u * 5 + own) * t * t;
                return c + d * e + UP * (h + R * (table ? .16f : .45f) * t * t + wave * k + lift);
            };
            const int nu = fine ? tmax(20, 64 - n * 4) : 12, nv = fine ? 9 : 3;
            net(m, nu, nv, true, UP, [&](float u, float t) { return P(u, t, .020f * T * (1 - t * .6f) + (fine ? rough * .035f * k * spot((int)(u * nu + .5f) % nu, (int)(t * nv + .5f), 2, own) : 0)); }, [&](float u, float t, vec3, vec3) { return mix(A * (.80f + .35f * spot((int)(u * nu + .5f) % nu, (int)(t * nv + .5f), 1, own)), B, smooth(.72f, 1, t)); });
            net(m, nu, tmax(2, nv / 2), true, -UP, [&](float u, float t) { return P(u, t, 0); }, [&](float, float t, vec3, vec3) { return mix(A * .5f, B * .8f, t * t); });
        }
    } else if (what == CO_FAN) {
        const int fans = tmin(many, 4);
        for (int i = 0; i < fans; i++) {
            Mold one;
            one.keep = m.keep;
            one.glow = lit;
            Rng own(sd + i, 97);
            const vec3 c = mix(A, C, fans > 1 ? own(0, .8f) : 0);
            branches(one, V(0, 0, 0), UP, .24f, .024f * T, fine ? (fans > 2 ? 4 : 5) : fans > 2 || i ? 3 : 4, { fine ? 4 : 3, fine ? 2 : 1, .25f, true, c, B }, own);
            float hi = .3f;
            for (const Vtx& t : one.v) hi = tmax(hi, t.p[1]);
            const size_t grown = one.v.size();
            for (int k = 0; k < (fine ? 420 / fans : 0) && grown; k++) { // the fine twigs, each out of a branch
                const Vtx& o = one.v[(size_t)(own() * .9999f * grown)];
                const vec3 p = V(o.p[0], o.p[1], o.p[2]);
                if (p.y < hi * .30f) continue;
                const float w = atan2f(p.x, p.y - hi * .2f) + (k & 1 ? .75f : -.75f), l = own(.05f, .10f);
                hose(one, { p, p + V(sinf(w), cosf(w), 0) * l }, { .0045f * T, .0025f * T }, 3, mix(c, B, own(0, .6f)), false);
            }
            const float a = i * 2.1f;
            spread(m, one, V(i * .16f * S * cosf(a), 0, i * .16f * S * sinf(a)), a * .4f, i ? r(.5f, .85f) : 1);
        }
    } else if (what == CO_TUBES) {
        const int n = tmin(many, 30);
        m.glow = lit;
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = sqrtf((i + .2f) / n), L = (1 - .5f * e) * r(.65f, 1);
            const vec3 bend = r.dir() * (L * .05f);
            tubeAt(m, V(cosf(a) * e * .22f * S, 0, sinf(a) * e * .22f * S), norm(round_(a) * (e * .55f * S) + UP), L, .062f * T * r(.7f, 1.1f), fine ? tmax(8, tmin(16, 260 / n)) : 5, fine ? tmax(5, tmin(12, 160 / n)) : 3, rough, mix(A, B, r(0, .8f)), C, sd, bend);
        }
        m.glow = false;
        plate(m, .30f * S, .10f, fine ? 20 : 8, sd, A * .7f, B * .5f);
    } else if (what == CO_BARREL) {
        for (int i = 0; i < tmin(many, 5); i++) {
            const float a = i * 2.2f + sd, k = i ? r(.35f, .6f) : 1, x = i ? .52f * S : 0;
            const vec3 c = V(cosf(a) * x, 0, sinf(a) * x);
            auto rib = [](float u, float t) { return powf(fabsf(sinf(u * PI * 15 + 1.5f * sinf(t * 6))), .7f); };
            net(
                m, fine ? 60 : 16, fine ? 28 : 7, true, BODY,
                [&](float u, float t) {
                    static const float X[8] = { .20f, .30f, .37f, .385f, .36f, .31f, .22f, 0 }, Y[8] = { 0, .20f, .48f, .74f, .97f, .93f, .55f, .50f };
                    const float f = t * 7;
                    const int j = tmin(6, (int)f);
                    return c + round_(2 * PI * u) * (lerpf(X[j], X[j + 1], f - j) * (1 + (t < .6f ? rough * .16f * rib(u, t) : 0)) * k * T) + UP * (lerpf(Y[j], Y[j + 1], f - j) * k * (1 + .05f * sinf(u * 12.566f)));
                },
                [&](float u, float t, vec3 p, vec3) { return t > .64f ? mix(B, C * .3f, smooth(.64f, .9f, t)) : mix(A * .65f, A, rib(u, t)) * (.8f + .4f * noise(p * 14.0f + V(50, 50, 50), sd)); });
        }
    } else if (what == CO_ANEMONE) {
        turned(m, V(0, 0, 0), UP, { { 0, .24f, B * .7f }, { .10f, .17f, B * .8f }, { .24f, .21f, B }, { .30f, .25f, B }, { .32f, .16f, C }, { .28f, 0, C * .6f } }, fine ? 24 : 9);
        const int n = fine ? 40 + many * 3 : 34;
        m.glow = lit;
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + 2.0f) / (n + 2)), a = i * GOLD, L = r(.28f, .42f), w = r(0, 6.28f);
            const vec3 p = V(cosf(a) * e * .22f, .29f, sinf(a) * e * .22f), d = norm(round_(a) * (e * 1.2f * S) + UP * (1.15f - e * .6f)), s = round_(w) * .06f, tip = p + d * L + UP * .05f - s * .5f;
            worm(m, { p, p + d * (L * .5f) + s, tip }, { .020f * T, .017f * T, .013f * T, .016f * T }, fine ? 5 : 3, fine ? 7 : 2, [&](float t, float, vec3, vec3) { return mix(A * .75f, t > .85f ? C : A, .3f + .7f * t); });
            if (fine) orb(m, tip, .019f * T, 6, 4, [&](vec3) { return C; });
        }
        m.glow = false;
    } else if (what == CO_STAR) {
        for (int i = 0; i < tmin(many, 9); i++) {
            const float a = i * GOLD, d = i ? .55f * S * sqrtf((float)i) : 0;
            const float k = i ? r(.35f, .7f) : 1;
            starAt(m, V(cosf(a) * d, .001f, sinf(a) * d), r(0, 6.28f), .5f * k, 5, T, fine, i % 3 == 1 ? C : A, B, sd + i);
        }
    } else if (what == CO_URCHIN) {
        const int n = tmin(many, 12), spines = fine ? tmax(90, 1800 / n) : tmax(24, 420 / n);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, d = i ? .56f * S * sqrtf((float)i) : 0, R = (i ? r(.45f, .85f) : 1) * .17f * tmin(T, 1.6f), t = R * .045f * (fine ? 1 : 1.7f);
            const vec3 c = V(cosf(a) * d, R * .85f, sinf(a) * d);
            orb(m, c, R, fine ? 14 : 6, fine ? 9 : 4, [&](vec3 k) { return B * (.8f + .3f * fabsf(sinf(atan2f(k.z, k.x) * 5))); });
            for (int k = 0; k < spines; k++) {
                const float y = 1 - 1.72f * (k + .5f) / spines, w = k * GOLD, e = sqrtf(tmax(0.0f, 1 - y * y)), L = R * r(1.4f, 2.1f) * (y < -.2f ? .5f : 1);
                const vec3 o = V(cosf(w) * e, y, sinf(w) * e), x = norm(cross(o, fabsf(o.y) < .9f ? UP : V(1, 0, 0))), z = cross(o, x);
                vec3 tip = c + o * (R + L);
                tip.y = tmax(tip.y, 0.0f);
                m.glow = lit && k % 5 == 0;
                for (int s = 0; s < 3; s++) {
                    const vec3 p = x * cosf(s * 2.0944f) + z * sinf(s * 2.0944f), p2 = x * cosf((s + 1) * 2.0944f) + z * sinf((s + 1) * 2.0944f);
                    m.tri(c + o * R + p * t, c + o * R + p2 * t, tip, mix(A, C, k % 3 * .3f), p + p2);
                }
            }
            m.glow = false;
        }
    } else if (what == CO_CLAM) {
        auto lip = [](float x) { return .070f * sinf(x * PI * 5); };
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f;
            for (int in = 0; in < 2; in++)
                net(
                    m, fine ? 60 : 16, fine ? 12 : 5, false, V(0, in ? .6f : -.2f, in ? -g : g),
                    [&](float x, float y) {
                        const float a = x * 2 - 1, w = sqrtf(tmax(0.0f, 1 - a * a * .92f)), h = y * (.62f * w + .06f), rib = (.5f + .5f * cosf(a * PI * 5)) * .05f * y;
                        return V(a * .5f, h, g * (sinf(PI * .62f * y) * (.26f * T * w + rib) * (in ? .82f : 1) + .10f * S * y - (y > .9f ? .05f : 0) + lip(x) * y * y * g * .9f));
                    },
                    [&](float x, float y, vec3 p, vec3) { return in ? mix(V(.85f, .82f, .78f), C, smooth(.45f, .75f, y)) : mix(A, B, clampf(patch(p, 9, sd, 1) - .1f + .25f * sinf(y * 40), 0, 1)) * (.75f + .25f * cosf((x * 2 - 1) * PI * 5)); });
            std::vector<vec3> l; // the soft edge that looks out
            std::vector<float> rr;
            for (int i = 0; i <= 24; i++) {
                const float a = i / 12.0f - 1, w = sqrtf(tmax(0.0f, 1 - a * a * .92f));
                l.push_back(V(a * .47f, .62f * w + .04f, g * (.08f * S + .20f * T * w - .03f) + lip(a * .5f + .5f) * .8f));
                rr.push_back(.040f * (i % 24 ? 1 : .4f));
            }
            m.glow = lit;
            worm(m, l, rr, fine ? 8 : 4, fine ? 96 : 24, [&](float t, float a, vec3, vec3) { return mix(spot((int)(t * 60), (int)(a * 3), 2, sd) > .7f ? V(.1f, .9f, .85f) : C * .5f, C, .5f + .5f * sinf(a)); });
            m.glow = false;
        }
        orb(m, V(0, .20f, 0), .12f, fine ? 16 : 6, fine ? 9 : 4, [&](vec3 d) { return C * (.55f + .35f * d.y); });
    } else if (what == CO_SHELLS) {
        for (int i = 0; i < tmin(many, 9); i++) {
            Mold one;
            one.keep = m.keep;
            const vec3 a = i % 3 == 1 ? C : A;
            const bool rich = fine && i < 4;
            if (i % 3 == 2) // half a scallop
                net(
                    one, rich ? 40 : 14, rich ? 10 : 4, false, UP,
                    [&](float x, float y) {
                        const float w = (x - .5f) * 2.3f, e = y * (.5f + .025f * cosf(w * 13));
                        return V(sinf(w) * e, .20f * sinf(PI * (.12f + .86f * y)) * (1 + .12f * cosf(w * 13) * y), .25f - cosf(w) * e);
                    },
                    [&](float x, float y, vec3, vec3) { return mix(a, B, .5f + .5f * sinf(y * 17)) * (.78f + .22f * cosf((x - .5f) * 2.3f * 13)); });
            else snail(one, .3f, i % 3 ? .9f : .42f, i % 3 ? 5.0f : 3.0f, rich, a, B, i % 3 ? 2.0f : 5.0f, sd + i, false);
            float lo = 1e9f;
            for (const Vtx& t : one.v) lo = tmin(lo, t.p[1]);
            const float t = i * GOLD + sd, d = i ? .48f * S * sqrtf((float)i) : 0, k = (i ? r(.45f, .8f) : 1) * (i % 3 == 1 ? .8f : 1);
            spread(m, one, V(cosf(t) * d, -lo * k, sinf(t) * d), r(-.8f, .8f), k);
        }
    } else if (what == CO_BOMMIE) {
        auto P = [&](vec3 d) { return V(d.x, d.y * .85f, d.z) * (.42f * (1 + .7f * bumpy(d, 1.3f, sd))) + UP * .12f; };
        net(
            m, fine ? 40 : 14, fine ? 20 : 7, true, BODY, [&](float u, float t) { return P(V(sinf(t * 1.9f) * cosf(2 * PI * u), cosf(t * 1.9f), sinf(t * 1.9f) * sinf(2 * PI * u))); },
            [&](float, float, vec3 p, vec3) { return mix(A, B, patch(p, 7, sd + 2)) * .8f; });
        const vec3 KIND[5] = { C, mix(C, V(1, .85f, .3f), .7f), mix(B, V(.75f, .35f, .75f), .7f), mix(A, V(.95f, .5f, .35f), .8f), V(.45f, .70f, .45f) };
        const int n = tmin(many, 26);
        for (int i = 0; i < n; i++) {
            Rng own(sd + i, 98);
            const float y = 1 - 1.05f * (i + .5f) / n, w = i * GOLD, e = sqrtf(1 - y * y), s = own(.7f, 1.2f) * T;
            const vec3 d = V(cosf(w) * e, y, sinf(w) * e), p = P(d), c = KIND[(int)(own() * 4.999f)];
            const int k = (int)(own() * 4.999f);
            m.glow = lit && k == 2;
            if (k == 0) brainAt(m, p - d * .02f, .085f * s, fine ? 20 : 6, .8f, sd + i, c, c * .5f);
            else if (k == 1) branches(m, p, norm(d + UP * .6f), .065f * s, .014f * s, fine ? 2 : 1, { fine ? 5 : 3, fine ? 2 : 1, .5f, false, c, mix(c, WH, .5f) }, own);
            else if (k == 2)
                for (int j = 0; j < (fine ? 5 : 3); j++) {
                    const vec3 f = norm(d + own.dir() * .5f + UP * .4f);
                    tubeAt(m, p, f, .13f * s, .020f * s, fine ? 7 : 4, 2, .3f, c, c * .5f, sd, V(0, 0, 0));
                }
            else if (k == 3)
                net(
                    m, fine ? 24 : 8, fine ? 4 : 2, true, UP, [&](float u, float t) { return p + round_(2 * PI * u) * (.12f * s * t * (1 + .10f * sinf(2 * PI * u * 5))) + UP * (.03f + .035f * s * t * t + .012f * sinf(2 * PI * u * 4) * t); },
                    [&](float, float t, vec3, vec3) { return mix(c * .75f, mix(c, WH, .35f), t); });
            else
                for (int j = 0; j < (fine ? 14 : 5); j++) {
                    const vec3 f = norm(d + own.dir() * .8f);
                    hose(m, { p, p + f * (.055f * s), p + f * (.09f * s) + UP * .012f }, { .007f * s, .005f * s }, 3, mix(c, WH, .2f * (j % 3)));
                }
        }
        m.glow = false;
    } else if (what == CO_SOFT) {
        const int n = tmin(many, 8), tw = fine ? tmax(10, 60 / n) : tmax(5, 16 / n);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, x = i ? .20f * S : 0, H = i ? r(.45f, .8f) : 1;
            const vec3 p = V(cosf(a) * x, 0, sinf(a) * x), top = p + V(r(-.1f, .1f), H, r(-.1f, .1f));
            worm(m, { p, (p + top) * .5f + V(r(-.05f, .05f), 0, r(-.05f, .05f)), top }, { .055f * T, .045f * T, .028f * T, .01f }, fine ? 9 : 5, fine ? 10 : 4, mix(A, WH, .35f));
            for (int k = 0; k < tw; k++) {
                const float t = .22f + .78f * (k + .5f) / tw, L = .24f * (1.15f - t) * r(.7f, 1.2f) * S * (H * .5f + .5f);
                const vec3 b = mix(p, top, t), e = b + round_(k * GOLD) * L + UP * (L * .5f);
                hose(m, { b, e }, { .016f * T, .010f * T }, fine ? 4 : 3, mix(A, WH, .25f), false);
                m.glow = lit;
                for (int j = 0; j < (fine ? 4 : 1); j++) orb(m, e + r.dir() * (fine ? .034f * T : 0), (fine ? .030f : .055f) * T, fine ? 6 : 5, 4, [&](vec3 d) { return mix(B, C, clampf(.5f + .5f * d.y, 0, 1)); });
                m.glow = false;
            }
        }
    } else {
        const int n = tmin(many, 14), leaves = fine ? tmin(20, 110 / n + 6) : 5;
        for (int i = 0; i < n; i++) { // sea pens: a quill with a feather on either side
            const float a = i * GOLD, x = i ? .22f * S * sqrtf((float)i) : 0, H = i ? r(.55f, .95f) : 1, w = r(0, 3.14f), bend = r(-.12f, .12f), lf = .66f * H / leaves;
            const vec3 p = V(cosf(a) * x, 0, sinf(a) * x), side = round_(w), n0 = cross(side, UP);
            auto at = [&](float t) { return p + UP * (H * t) + side * (bend * t * t); };
            worm(m, { at(0), at(.5f), at(1) }, { .020f * T, .024f * T, .006f }, fine ? 7 : 3, fine ? 8 : 3, B);
            m.glow = lit;
            for (int k = 0; k < leaves; k++)
                for (int two = 0; two < 2; two++) {
                    const float t = .30f + .66f * k / leaves, L = .19f * sinf(PI * (.12f + .84f * k / leaves)) * tmin(S, 1.5f) * (H * .5f + .5f);
                    const vec3 b = at(t), e = b + side * ((two ? 1 : -1) * L) + UP * (L * .75f) + n0 * (L * .2f), mid = mix(b, e, .6f) + UP * .02f, d = UP * (lf * .95f);
                    m.quad(b, mid, mid + d, b + d, A, n0);
                    m.tri(mid, e, mid + d, C, n0);
                }
            m.glow = false;
        }
    }
    putDown(m, out, v[CR_SIZE], sd);
}

// ---- weeds
static const char* const WEEDS[] = { "kelp", "seagrass", "red weed", "sea lettuce", "bladder weed" };
enum { SW_KELP, SW_GRASS, SW_RED, SW_LETTUCE, SW_BLADDER };
enum { WE_WHAT, WE_SIZE, WE_MANY, WE_LEAVES, WE_SPREAD, WE_BEND, WE_GLOW };
static const Knob SEAPLANT[] = {
    { "what", 0, 4, 1, 0, WEEDS },
    { "size, m", .1f, 45, .05f, 0, 0 },
    { "how many", 1, 60, 1, 0, 0 },
    { "leaves", .2f, 2.5f, .01f, 0, 0 },
    { "spread out", .1f, 3, .01f, 0, 0 },
    { "bent", 0, 1, .01f, 0, 0 },
    { "glows", 0, 1, 1, 0, NOYES },
};
static void ribbon(Mold& m, const std::vector<vec3>& line, vec3 side, float w, float wave, int rows, int across, vec3 a, vec3 b, float ph) { // a long leaf with a wavy edge
    net(
        m, across, rows, false, norm(cross(side, UP) + V(0, .3f, 0)),
        [&](float u, float v) {
            const float x = u * 2 - 1, k = w * powf(tmax(0.0f, sinf(PI * clampf(v * .93f + .05f, 0, 1))), .6f);
            const vec3 n = norm(cross(side, onLine(line, tmin(1.0f, v + .05f)) - onLine(line, tmax(0.0f, v - .05f))) + V(0, 1e-6f, 0));
            return onLine(line, v) + side * (x * k) + n * (wave * w * x * sinf(v * 19 + ph + (x > 0 ? 1.7f : 0)));
        },
        [&](float u, float v, vec3, vec3) { return mix(a, b, clampf(v * .8f + .25f * fabsf(u * 2 - 1) + .12f * sinf(v * 31 + ph), 0, 1)); });
}
static void seaPlant(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[WE_WHAT], many = (int)v[WE_MANY];
    const float big = v[WE_LEAVES], S = v[WE_SPREAD], bent = v[WE_BEND];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2];
    const bool lit = v[WE_GLOW] > .5f;
    Mold m;
    m.keep = out.keep;
    Rng r(q.seed, 93);
    if (what == SW_KELP) { // as tall as a house: thin, with a float under every leaf
        const int n = tmin(many, 9), leaves = fine ? tmax(12, 110 / n) : tmax(8, 48 / n);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD + q.seed, x = i ? .045f * S * sqrtf((float)i) : 0, H = i ? r(.62f, .97f) : 1, ph = r(0, 6.28f);
            std::vector<vec3> l;
            for (int k = 0; k <= 7; k++) {
                const float t = k / 7.0f;
                l.push_back(V(cosf(a) * x * (1 + t) + bent * .10f * sinf(t * 5 + ph) * t, H * t, sinf(a) * x * (1 + t) + bent * .08f * cosf(t * 4 + ph) * t));
            }
            worm(m, l, { .0045f, .0036f, .0030f, .0015f }, fine ? 6 : 3, fine ? 18 : 7, C);
            for (int k = 0; k < leaves; k++) {
                const float t = .06f + .93f * (k + r(0, .6f)) / leaves, w = k * 2.2f + ph, L = .16f * big * r(.7f, 1.15f) * (t > .9f ? .7f : 1);
                const float e0 = r(-.05f, .25f), e1 = r(-.3f, .2f), tilt = r(-.5f, .5f), shade = r(.8f, 1.1f);
                const vec3 p = onLine(l, t), d = round_(w);
                m.glow = lit;
                if (fine) orb(m, p + d * .007f, .0065f, 6, 4, [&](vec3) { return mix(C, B, .5f); });
                m.glow = false;
                ribbon(m, { p + d * .010f, p + d * (L * .4f) + UP * (L * .16f), p + d * (L * .75f) + UP * (L * e0), p + d * L + UP * (L * e1) }, norm(V(-d.z, tilt, d.x)), .0165f * big, .35f, fine ? 8 : 3, fine ? 2 : 1, A * shade, B, ph + k);
            }
        }
        for (int i = 0; i < (fine ? 16 : 5); i++) { // what holds it to the rock
            const float a = i * GOLD;
            hose(m, { UP * .020f, round_(a) * (.018f + .02f * S) + UP * .010f, round_(a + .3f) * (.030f + .03f * S) }, { .0035f, .002f }, 3, C * .8f);
        }
    } else if (what == SW_GRASS) {
        const int n = many * 2;
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = sqrtf((i + .5f) / n) * .36f * S, H = r(.45f, 1), w = r(0, 6.28f), c0 = r(.75f, 1), c1 = r(0, .7f);
            if (!fine && i % 2) continue;
            const vec3 p = V(cosf(a) * e, 0, sinf(a) * e), d = round_(w) * (bent * .5f * H);
            m.glow = lit && i % 4 == 0;
            ribbon(m, { p, p + d * .15f + UP * (H * .4f), p + d * .5f + UP * (H * .75f), p + d + UP * (H * (1 - .2f * bent)) }, round_(w + PI / 2), .016f * big * (fine ? 1 : 1.6f), .1f, fine ? 6 : 3, 1, A * c0, mix(B, C, c1), (float)i);
        }
        m.glow = false;
    } else if (what == SW_RED) {
        const int n = tmin(many, 14);
        std::function<void(vec3, vec3, float, float, int, vec3, Rng&)> go = [&](vec3 p, vec3 d, float L, float w, int depth, vec3 side, Rng& own) {
            const vec3 e = p + d * L, face = cross(d, side);
            m.quad(p - side * w, p + side * w, e + side * (w * .7f), e - side * (w * .7f), mix(A, B, 1 - depth * .2f), face);
            if (!depth) {
                m.tri(e - side * (w * 2), e + side * (w * 2), e + d * (w * 4), mix(B, C, own()), face);
                return;
            }
            const int k1 = depth > 1 && own() < .5f ? 3 : 2;
            for (int k = 0; k < k1; k++) {
                const float a = own(.35f, .8f), b = own(-.25f, .25f), c = own(.65f, .9f), t = own(-.3f, .3f);
                go(e, norm(d + side * ((k == 2 ? 0 : k ? 1 : -1) * a) + face * b + UP * .15f), L * c, w * .74f, depth - 1, norm(side + face * t), own);
            }
        };
        m.glow = lit;
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD;
            Rng own(q.seed + i, 99);
            const float w = own(0, 6.28f);
            go(round_(a) * (.10f * S * sqrtf((float)i)), norm(round_(a) * (.25f + .3f * bent) + UP), .22f, .014f * big, fine ? (n > 8 ? 4 : 5) : n > 5 ? 3 : 4, round_(w), own);
        }
        m.glow = false;
    } else if (what == SW_LETTUCE) {
        const int n = tmin(many, 16);
        m.glow = lit;
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, w = a + r(-.4f, .4f), H = r(.6f, 1), W = .40f * big;
            const vec3 p = round_(a) * (.07f * S * sqrtf((float)i)), d = round_(a), s = round_(w + PI / 2);
            net(
                m, fine ? tmax(14, 150 / n) : 6, fine ? tmax(7, 60 / n) : 3, false, d + UP * .3f,
                [&](float u, float t) {
                    const float x = u * 2 - 1, k = W * powf(t, .7f) * (1 - .2f * t);
                    return p + s * (x * k * .8f) + d * (t * t * .32f * S + .09f * t * sinf(x * 9 + i) + .06f * t * t * sinf(x * 23 + i * 2)) + UP * (H * (t - .25f * t * t * x * x) + .03f * t * sinf(x * 14 + i));
                },
                [&](float u, float t, vec3, vec3) { return mix(A, B, t) * (.85f + .2f * fabsf(sinf(u * 17 + t * 3))); });
        }
        m.glow = false;
    } else {
        const int n = tmin(many, 16), k1 = fine ? tmax(8, 90 / n) : tmax(4, 24 / n);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, x = .14f * S * sqrtf((float)i), H = i ? r(.5f, .95f) : 1, ph = r(0, 6.28f);
            std::vector<vec3> l;
            for (int k = 0; k <= 5; k++) l.push_back(round_(a) * x + UP * (H * k / 5.0f) + round_(ph + k) * (.025f * bent * k));
            worm(m, l, { .010f, .007f, .004f }, fine ? 5 : 3, fine ? 10 : 4, A);
            for (int k = 0; k < k1; k++) {
                const float t = .2f + .8f * (k + .5f) / k1, w = k * GOLD + ph, L = .09f * big * (1.3f - t * .6f);
                const vec3 p = onLine(l, t), e = p + round_(w) * L + UP * (L * .7f), c = mix(B, C, r());
                hose(m, { p, e }, { .004f }, 3, A, false);
                m.glow = lit;
                pillow(m, e, V(.022f, 0, 0) * big, V(0, .030f, 0) * big, V(0, 0, .022f) * big, 1, fine ? 7 : 4, fine ? 5 : 3, c);
                m.glow = false;
                m.tri(p, p + round_(w + 1.4f) * (L * 1.3f) + UP * (L * .4f), p + round_(w + 1.9f) * (L * 1.1f) + UP * (L * .9f), mix(A, B, .5f), UP + round_(w));
            }
        }
    }
    putDown(m, out, v[WE_SIZE], q.seed);
}
