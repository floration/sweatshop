// growair.h - what is in the air, grown from knobs: aircraft, balloons and airships, birds, and clouds as solid models. Included by grow.h,
// inside its namespace, after growmach.h. An aircraft is a body, wings, a tail, engines, rotors and something to stand on, in any mixture.
// All of them look toward -z, and their lowest point is at 0.
#pragma once

enum { K_AIRCRAFT = 16, K_BALLOON = 17, K_BIRDS = 18, K_CLOUD = 19 }; // their places among the kinds
static const char* const COCKPITS[] = { "none", "windows in the nose", "bubble", "open", "all glass", "cabin" };
static const char* const WINGS[] = { "low", "in the middle", "high", "two, one over the other", "three" };
static const char* const TAILS[] = { "plain", "T", "two fins", "V", "none", "boom with a rotor" };
static const char* const ENGINES[] = { "none", "jets under the wings", "jets at the tail", "jet in the body", "propeller in front", "propellers on the wings", "propeller behind" };
static const char* const ROTORS[] = { "none", "one on top", "front and back", "four on arms", "six on arms" };
static const char* const GEARS[] = { "nothing", "wheels", "wheels, one at the tail", "floats", "skids" };
static const char* const LIVERY[] = { "plain", "stripe", "belly", "tail", "patches" };
static const char* const LEAVEOUT[] = { "there", "left out" };
enum { CO_NONE, CO_NOSE, CO_BUBBLE, CO_OPEN, CO_GLASS, CO_CABIN };
enum { WI_LOW, WI_MID, WI_HIGH, WI_TWO, WI_THREE };
enum { TA_PLAIN, TA_T, TA_TWIN, TA_V, TA_NONE, TA_BOOM };
enum { EN_NONE, EN_WINGJET, EN_TAILJET, EN_BODYJET, EN_NOSE, EN_WINGPROP, EN_PUSH };
enum { RO_NONE, RO_ONE, RO_TANDEM, RO_FOUR, RO_SIX };
enum { ST_NONE, ST_WHEELS, ST_TAILWHEEL, ST_FLOATS, ST_SKIDS };
enum { LI_PLAIN, LI_STRIPE, LI_BELLY, LI_TAIL, LI_PATCHES };
enum { AI_LONG, AI_WIDE, AI_HIGH, AI_POINT, AI_RISE, AI_COCKPIT, AI_ROWS, AI_SPAN, AI_CHORD, AI_TAPER, AI_SWEEP, AI_WINGS, AI_LIFT, AI_TAIL, AI_TSIZE, AI_ENGINE, AI_ENGINES, AI_ESIZE, AI_ROTOR, AI_BLADE, AI_STAND, AI_PAINT, AI_LEAVE };
static const Knob AIRCRAFT[] = {
    { "length, m", .3f, 80, .1f, "body", 0 },
    { "width, m", .08f, 8, .01f, 0, 0 },
    { "height, m", .05f, 9, .01f, 0, 0 },
    { "pointed nose", 0, 1, .01f, 0, 0 },
    { "tail drawn up", 0, 1, .01f, 0, 0 },
    { "cockpit", 0, 5, 1, 0, COCKPITS },
    { "rows of windows", 0, 2, 1, 0, 0 },
    { "wing span, m", 0, 90, .1f, "wings", 0 },
    { "wing depth, m", .05f, 20, .05f, 0, 0 },
    { "taper", 0, 1, .01f, 0, 0 },
    { "swept back, degrees", -25, 65, 1, 0, 0 },
    { "they sit", 0, 4, 1, 0, WINGS },
    { "tips up, degrees", -12, 15, .5f, 0, 0 },
    { "tail", 0, 5, 1, "tail and engines", TAILS },
    { "height of the fin, m", .05f, 14, .05f, 0, 0 },
    { "engines", 0, 6, 1, 0, ENGINES },
    { "how many", 1, 8, 1, 0, 0 },
    { "engine, m", .05f, 5, .01f, 0, 0 },
    { "rotors", 0, 4, 1, 0, ROTORS },
    { "propeller or rotor, m", .1f, 30, .05f, 0, 0 },
    { "stands on", 0, 4, 1, "looks", GEARS },
    { "painted", 0, 4, 1, 0, LIVERY },
    { "propellers", 0, 1, 1, 0, LEAVEOUT },
};
struct Spin { // something that turns: where, round what, how far it reaches
    vec3 c, axis;
    float r, chord;
    int n;
};
struct Craft { // what a flying one needs besides its triangles
    std::vector<Spin> spin;
    vec3 tip[2], tail;
};

// A shape turned round an axis: how far along, how thick, what color from there to the next.
struct Turn {
    float along, r;
    vec3 col;
};
static void lathe(Mold& m, vec3 o, vec3 ax, const std::vector<Turn>& p, int n) {
    vec3 x = norm(fabsf(ax.y) < .9f ? cross(ax, UP) : cross(ax, V(1, 0, 0))), y = cross(ax, x);
    for (size_t j = 0; j + 1 < p.size(); j++) {
        const Turn &a = p[j], &b = p[j + 1];
        const float da = b.along - a.along, dr = b.r - a.r;
        for (int i = 0; i < n; i++) {
            vec3 d0 = x * cosf(2 * PI * i / n) + y * sinf(2 * PI * i / n), d1 = x * cosf(2 * PI * (i + 1) / n) + y * sinf(2 * PI * (i + 1) / n);
            vec3 out = (d0 + d1) * (.5f * da) - ax * dr; // to the left of the way the line runs
            vec3 a0 = o + ax * a.along + d0 * a.r, a1 = o + ax * a.along + d1 * a.r, b0 = o + ax * b.along + d0 * b.r, b1 = o + ax * b.along + d1 * b.r;
            if (a.r > 1e-4f) m.tri(a0, a1, b1, a.col, out);
            if (b.r > 1e-4f) m.tri(a0, b1, b0, a.col, out);
        }
    }
}
// A wing or a fin. a, b: its front edge at the root and at the tip; back: which way its depth runs; up: its thick side.
static void foil(Mold& m, bool fine, vec3 a, vec3 b, vec3 back, vec3 up, float ca, float cb, float th, vec3 col, vec3 edge) {
    static const float S[6][2] = { { 0, 0 }, { .20f, .60f }, { .66f, .36f }, { 1, 0 }, { .66f, -.14f }, { .20f, -.40f } };
    const int n = fine ? 6 : 2;
    const vec3 out = norm(b - a);
    vec3 was[6];
    for (int i = 0; i <= n; i++) {
        const bool end = i == n; // the last bit is rounded off
        float t = end ? 1 : i / (float)(n - 1) * (1 - .35f * cb / tmax(len(b - a), cb));
        float c = lerpf(ca, cb, t) * (end ? .62f : 1), k = c * th * (end ? .35f : 1);
        vec3 o = mix(a, b, t) + back * (end ? cb * .2f : 0), now[6];
        for (int j = 0; j < 6; j++) now[j] = o + back * (S[j][0] * c) + up * (S[j][1] * k);
        if (i) {
            vec3 q = end ? edge : col;
            for (int j = 0; j < 6; j++) {
                int l = (j + 1) % 6;
                vec3 mid = (was[j] + now[l]) * .5f - (o + back * (c * .5f));
                m.quad(was[j], now[j], now[l], was[l], q * (j == 2 || j == 3 ? .90f : j > 3 ? .94f : 1), up * dot(mid, up) - back * (j == 5 || j == 0 ? .3f * c : 0));
            }
            if (end)
                for (int j = 1; j + 1 < 6; j++) m.tri(now[0], now[j], now[j + 1], q, out);
        }
        for (int j = 0; j < 6; j++) was[j] = now[j];
    }
}
static void blades(Mold& m, bool fine, const Spin& s, float turn, vec3 col, vec3 tip) {
    vec3 x = norm(fabsf(s.axis.y) < .9f ? cross(s.axis, UP) : cross(s.axis, V(1, 0, 0))), y = cross(s.axis, x);
    for (int b = 0; b < s.n; b++) {
        float a = turn + b * 2 * PI / s.n;
        vec3 d = x * cosf(a) + y * sinf(a), t = cross(s.axis, d), was[2];
        const int k = fine ? 4 : 1;
        for (int i = 0; i <= k; i++) {
            float p = i / (float)k, w = s.chord * (i == 0 && fine ? .55f : p > .99f ? .7f : 1), tw = lerpf(.6f, .15f, p) * (s.r > 3 ? .3f : 1);
            vec3 e = t * cosf(tw) + s.axis * sinf(tw), c = s.c + d * (s.r * lerpf(.06f, 1, p)) - s.axis * (s.r > 3 ? s.r * .035f * p * p : 0), now[2] = { c - e * (w * .4f), c + e * (w * .6f) };
            if (i) {
                vec3 q = i == k && fine ? tip : col, up = cross(d, e);
                m.quad(was[0], now[0], now[1], was[1], q, up);
                m.quad(was[0] - up * (w * .07f), now[0] - up * (w * .07f), now[1] - up * (w * .07f), was[1] - up * (w * .07f), q * .8f, -up);
            }
            was[0] = now[0], was[1] = now[1];
        }
    }
}

static void craft(const Made& q, Mold& out, bool fine, Craft* tell) {
    const float* v = q.v;
    Mold m;
    m.keep = out.keep;
    Rng r(q.seed);
    Fab f(m, fine, q.seed, 0);
    const float L = v[AI_LONG], rw = v[AI_WIDE] * .5f, rh = v[AI_HIGH] * .5f, point = v[AI_POINT], half = v[AI_SPAN] * .5f, chord = tmin(v[AI_CHORD], L * .9f), D = PI / 180, ts = v[AI_TSIZE];
    const int cock = (int)v[AI_COCKPIT], wings = (int)v[AI_WINGS], tail = (int)v[AI_TAIL], eng = (int)v[AI_ENGINE], rot = (int)v[AI_ROTOR], stand = (int)v[AI_STAND], paint = (int)v[AI_PAINT], ne = (int)v[AI_ENGINES];
    const bool boom = tail == TA_BOOM, there = v[AI_LEAVE] < .5f, drone = rot >= RO_FOUR;
    Rng own(q.seed, 31); // the paint of each has aged its own way; the one in the catalog is new
    const float w0_ = q.seed == 7 ? 1 : own(.88f, .97f), w1_ = q.seed == 7 ? 1 : own(.80f, .97f);
    const vec3 c0 = q.c[0] * w0_, c1 = q.c[1] * w1_, c2 = q.c[2] * w0_, DARK = V(.10f, .10f, .11f), STEEL = V(.55f, .56f, .58f), GL = GLASS * .8f;
    std::vector<Spin> spin;

    // ---- the body: rings from the nose (t = 0) to the tail (t = 1)
    const float nf = (boom ? .55f : 1) * lerpf(.10f, .36f, point), tf = boom ? .24f : rot == RO_TANDEM ? .12f : .42f, bEnd = boom ? .40f : 1 - tf, thin = eng == EN_BODYJET ? .52f : rot == RO_TANDEM ? .75f : drone ? .6f : .10f;
    auto fat = [&](float t) {
        if (t < nf) {
            float x = clampf(t / nf, 0, 1);
            return lerpf(sqrtf(tmax(0.0f, 1 - (1 - x) * (1 - x))), powf(x, .85f), point * .75f);
        }
        if (boom) return t < bEnd ? 1.0f : t < bEnd + tf ? lerpf(1, .17f, smooth(0, 1, (t - bEnd) / tf)) : lerpf(.17f, .11f, (t - bEnd - tf) / (1 - bEnd - tf));
        return t < bEnd ? 1.0f : 1 - (1 - thin) * powf((t - bEnd) / tf, 1.55f);
    };
    auto mid = [&](float t) { return t < nf ? -.22f * rh * (1 - fat(t)) * (1 - point * .5f) : v[AI_RISE] * rh * (1 - fat(t)); };
    auto S = [&](float t) { return L * (.5f - t); };
    auto B = [&](float t, float a, float lift) { return f.at(S(t), cosf(a) * (rw * fat(t) + lift), mid(t) + sinf(a) * (rh * fat(t) + lift)); };
    std::vector<float> ts_;
    const int nn = fine ? 8 : 3, nm = fine ? 6 : 2, nt = fine ? 10 : 4;
    for (int i = 0; i <= nn; i++) ts_.push_back(nf * (1 - cosf(PI * .5f * i / nn)) * (1 - .15f * point) + nf * .15f * point * i / nn);
    for (int i = 1; i <= nm; i++) ts_.push_back(lerpf(nf, bEnd, i / (float)nm));
    if (boom) {
        for (int i = 1; i <= nt; i++) ts_.push_back(bEnd + tf * i / nt);
        ts_.push_back(1);
    } else
        for (int i = 1; i <= nt; i++) ts_.push_back(bEnd + tf * i / nt);
    const int side = fine ? 20 : 8;
    for (size_t j = 0; j + 1 < ts_.size(); j++)
        for (int i = 0; i < side; i++) {
            float a0 = 2 * PI * (i + .5f) / side, a1 = 2 * PI * (i + 1.5f) / side, t0 = ts_[j], t1 = ts_[j + 1], am = (a0 + a1) * .5f, tm = (t0 + t1) * .5f, up = sinf(am);
            vec3 col = c0, out_ = f.way(0, cosf(am), sinf(am));
            if (paint == LI_BELLY && up < -.2f) col = c1;
            if (paint == LI_TAIL && tm > .74f - .06f * up) col = c1;
            if (paint == LI_PATCHES && noise(V(tm * L * .55f + 40, up * 1.3f + 40, cosf(am) * 1.3f + 40), q.seed + 4) > .52f) col = c1;
            if (t0 <= 1e-5f) m.tri(B(0, 0, 0), B(t1, a0, 0), B(t1, a1, 0), col, out_ + f.F * .5f);
            else m.quad(B(t0, a0, 0), B(t1, a0, 0), B(t1, a1, 0), B(t0, a1, 0), col, out_);
            if (j + 2 == ts_.size()) m.tri(B(1, a0, 0), B(1, a1, 0), f.at(S(1), 0, mid(1)), eng == EN_BODYJET ? DARK : col * .85f, -f.F);
        }
    const float E = tmax(.006f, tmin(rw, rh) * .012f) * (fine ? 1 : 2.5f); // how far paint and glass lie in front of it
    auto patch = [&](float t0, float t1, float a0, float a1, vec3 col, float lift = 1) { // a piece of skin of another color. a in degrees: 0 right, 90 up
        int x = fine ? tmax(1, tmin(16, (int)(fabsf(t1 - t0) * 26 + 1))) : tmax(1, (int)(fabsf(t1 - t0) * 8)), y = tmax(1, (int)(fabsf(a1 - a0) / (fine ? 18 : 45) + .7f));
        for (int i = 0; i < x; i++)
            for (int j = 0; j < y; j++) {
                float p0 = lerpf(t0, t1, i / (float)x), p1 = lerpf(t0, t1, (i + 1) / (float)x), b0 = lerpf(a0, a1, j / (float)y) * D, b1 = lerpf(a0, a1, (j + 1) / (float)y) * D;
                m.quad(B(p0, b0, E * lift), B(p1, b0, E * lift), B(p1, b1, E * lift), B(p0, b1, E * lift), col, f.way(0, cosf((b0 + b1) * .5f), sinf((b0 + b1) * .5f)));
            }
    };
    if (paint == LI_STRIPE)
        for (int two = 0; two < 2; two++) patch(nf * .5f, boom ? bEnd + tf : .97f, two ? 188.0f : -8.0f, two ? 172.0f : 8.0f, c1, .6f);

    // ---- where you sit
    float top = rh, cabT = 0; // the highest there is above the middle, for what goes on top
    if (cock == CO_NOSE) {
        const int n = fine ? 6 : 1;
        for (int i = 0; i < n; i++) patch(nf * .40f, nf * (i == 0 || i == n - 1 ? .86f : .70f), 34 + 112 * (i + .06f) / n, 34 + 112 * (i + .94f) / n, GL);
    } else if (cock == CO_BUBBLE) {
        float t0 = nf * .62f, l = clampf(rh * 3.4f, 0, L * .30f), h = rh * .62f, s = S(t0) - l * .5f, y0 = mid(t0 + l * .5f / L) + rh * .72f;
        std::vector<vec3> was;
        const int nx = fine ? 12 : 5, ny = fine ? 8 : 4;
        for (int i = 0; i <= nx; i++) {
            float p = i / (float)nx, k = sqrtf(tmax(0.0f, sinf(PI * powf(p, .72f)))), hh = h * k, ww = rw * .62f * powf(k, .8f);
            std::vector<vec3> now;
            for (int j = 0; j <= ny; j++) now.push_back(f.at(s + l * (.5f - p), cosf(PI * j / ny) * ww, y0 + sinf(PI * j / ny) * hh));
            if (i)
                for (int j = 0; j < ny; j++) m.quad(was[j], now[j], now[j + 1], was[j + 1], fine && (i == 4 || i == 9) ? c0 * .8f : GL * (1 + .5f * sinf(PI * (j + .5f) / ny)), f.way(.25f * (.5f - p), cosf(PI * (j + .5f) / ny), sinf(PI * (j + .5f) / ny)));
            was = now;
        }
        top = y0 + h;
    } else if (cock == CO_OPEN) {
        float t = nf + .13f, l = tmin(.8f, L * .11f), w = rw * .62f, y0 = mid(t) + rh * .93f;
        for (int two = 0; two < (L > 6.8f ? 2 : 1); two++) {
            float s = S(t) - two * l * 1.7f;
            m.ball(f.at(s, 0, y0 - rh * .02f), V(w, rh * .13f, l * .5f), fine ? 14 : 8, fine ? 6 : 4, V(.17f, .11f, .07f), 0, 1, .1f);
            vec3 a = f.at(s + l * .55f, -w * .8f, y0), b = f.at(s + l * .55f, w * .8f, y0);
            m.quad(a, b, b + f.way(-l * .28f, -w * .2f, l * .42f), a + f.way(-l * .28f, w * .2f, l * .42f), GL * 1.6f, f.F + UP);
            if (fine) f.brick(s - l * .62f, s - l * .48f, -w * .4f, w * .4f, y0 - .02f, y0 + l * .26f, V(.32f, .19f, .11f));
        }
    } else if (cock == CO_GLASS) {
        const float t1 = boom || rot == RO_TANDEM ? nf * 1.35f : nf;
        patch(.004f, t1, -24, 204, GL * 1.9f);
        for (int two = 0; two < 2; two++) patch(t1 + .02f, t1 + .10f, two ? 172.0f : 8.0f, two ? 120.0f : 60.0f, GL * 1.9f);
        if (fine)
            for (int i = 0; i < 5; i++) patch(.006f, t1, 18 + 36.0f * i - 1.6f, 18 + 36.0f * i + 1.6f, c0 * .9f, 1.8f);
        patch(t1 * .97f, t1 * 1.03f, -24, 204, c0 * .9f, 1.8f);
    } else if (cock == CO_CABIN) {
        float t0 = nf + .02f, t1 = tmin(.60f, t0 + .27f), h = rh * .95f;
        cabin(f, S(t1), S(t0), -rw * .92f, rw * .92f, mid(t0) + rh * .55f, rh + h, (S(t0) - S(t1)) * .10f, (S(t0) - S(t1)) * .22f, rw * .10f, 2, c0, c0, GLASS, false, true);
        f.beam(f.at(S(t1) + (S(t0) - S(t1)) * .14f, 0, rh + h * .72f), f.at(S(tmin(.93f, t1 + .30f)), 0, rh * .55f + mid(.8f) * .6f), rw * 1.1f, rw * .3f, h * .52f, rh * .2f, c0 * .98f); // the back runs down from the roof
        top = rh + h;
        cabT = h;
    }
    const float w0 = nf + .035f, w1 = boom ? bEnd : .80f;
    for (int row = 0; row < (int)v[AI_ROWS]; row++) {
        float a = row ? 44.0f : 15.0f, tall = clampf(.40f / tmax(rh, .1f), .05f, .5f) / D * .5f;
        if (!fine) {
            for (int two = 0; two < 2; two++) patch(w0, w1, two ? 180 - a + tall * .5f : a - tall * .5f, two ? 180 - a - tall * .5f : a + tall * .5f, mix(c0, GL, .55f), 1.3f);
            continue;
        }
        int n = tmin(42, (int)((w1 - w0) * L * (row ? .6f : 1) / 1.05f));
        for (int i = 0; i < n; i++)
            for (int two = 0; two < 2; two++) {
                float t = lerpf(w0, row ? lerpf(w0, w1, .6f) : w1, (i + .5f) / n), e = .19f / L;
                patch(t - e, t + e, two ? 180 - a + tall * .5f : a - tall * .5f, two ? 180 - a - tall * .5f : a + tall * .5f, GL, 1.3f);
            }
        if (!row)
            for (int k = 0; k < 2; k++)
                for (int two = 0; two < 2; two++) patch((k ? w1 + .004f : w0 - .026f), (k ? w1 + .022f : w0 - .008f), two ? 196.0f : -16.0f, two ? 146.0f : 34.0f, c0 * .80f, 1.1f);
    }

    // ---- wings
    const float sw = tanf(v[AI_SWEEP] * D), dh = tanf(v[AI_LIFT] * D), tipC = tmax(chord * (1 - v[AI_TAPER] * .88f), .02f), th = eng == EN_BODYJET || tail == TA_NONE ? .055f : .12f;
    const float lead = tmin(L * .47f, L * .05f + sw * half * .30f + chord * .5f), wh = wings == WI_HIGH ? (cabT > 0 ? top - rh * .06f : rh * .84f) : wings == WI_MID ? 0 : -rh * .62f;
    auto front = [&](float u) { return lead - sw * tmax(0.0f, u - rw * .3f); };
    auto high = [&](float u) { return wh + dh * tmax(0.0f, u - rw * .3f); };
    auto depth = [&](float u) { return lerpf(chord, tipC, clampf(u / tmax(half, .01f), 0, 1)); };
    std::vector<float> tiers;
    if (half > rw * 1.05f) {
        tiers.push_back(0);
        float gap = tmax(chord * .95f, rh * 2.3f);
        if (wings == WI_TWO) tiers.push_back(gap);
        if (wings == WI_THREE) tiers.push_back(gap * .72f), tiers.push_back(gap * 1.44f);
    }
    for (size_t k = 0; k < tiers.size(); k++)
        for (int two = 0; two < 2; two++) {
            float g = two ? 1.0f : -1.0f, ahead = k * chord * .22f, u0 = k ? 0 : rw * .3f, hf = half * (k ? 1.0f : tiers.size() > 1 ? .93f : 1.0f);
            foil(m, fine, f.at(front(u0) + ahead, g * u0, high(u0) + tiers[k]), f.at(front(hf) + ahead, g * hf, high(hf) + tiers[k]), -f.F, UP, chord, tipC, th, c2, paint == LI_TAIL || paint == LI_STRIPE ? c1 : c2 * .92f);
            if (fine && tiers.size() == 1 && half > 1.5f && tail != TA_NONE) // the parts that move
                for (int e = 0; e < 2; e++) {
                    float a = hf * (e ? .62f : .24f), b = hf * (e ? .93f : .58f);
                    vec3 p0 = f.at(front(a) - depth(a) * .72f, g * a, high(a) + depth(a) * th * .34f), p1 = f.at(front(b) - depth(b) * .72f, g * b, high(b) + depth(b) * th * .34f);
                    m.quad(p0, p1, p1 - f.F * (.016f * chord), p0 - f.F * (.016f * chord), DARK * 2, UP);
                }
            if (fine && half > 13 && eng == EN_WINGJET) foil(m, fine, f.at(front(hf) - tipC * .25f, g * hf * .995f, high(hf)), f.at(front(hf) - tipC * 1.05f, g * (hf + tipC * .22f), high(hf) + tipC * 1.05f), -f.F, f.way(0, g, 0), tipC * .7f, tipC * .3f, .09f, c1, c1);
        }
    if (tiers.size() > 1) { // struts and wires between them
        const float hi = tiers.back();
        for (int two = 0; two < 2; two++)
            for (int k = 0; k < (half > 5 ? 2 : 1); k++) {
                float g = two ? 1.0f : -1.0f, u = half * (k ? .42f : .78f), s = front(u);
                for (int e = 0; e < 2; e++) f.beam(f.at(s - chord * (e ? .72f : .12f), g * u, high(u)), f.at(s - chord * (e ? .72f : .12f) + chord * .22f * (tiers.size() - 1), g * u, high(u) + hi), .07f, .07f, .035f, .035f, V(.55f, .42f, .26f));
                if (fine) {
                    float w = k || half <= 5 ? rw * .8f : half * .42f;
                    bar(m, f.at(s - chord * .4f, g * u, high(u)), f.at(s - chord * .2f, g * w, high(w) + hi), .006f, 3, STEEL);
                    bar(m, f.at(s - chord * .2f, g * u, high(u) + hi), f.at(s - chord * .4f, g * w, high(w)), .006f, 3, STEEL);
                }
            }
        for (int two = 0; two < 2; two++)
            for (int e = 0; e < 2; e++) f.beam(f.at(front(0) - chord * (e ? .65f : .1f), (two ? 1.0f : -1.0f) * rw * .7f, rh * .7f), f.at(front(0) - chord * (e ? .5f : 0), (two ? 1.0f : -1.0f) * rw * 1.1f, wh + hi), .06f, .06f, .03f, .03f, V(.55f, .42f, .26f));
    } else if (tiers.size() && wings == WI_HIGH && half < 11 && eng >= EN_NOSE)
        for (int two = 0; two < 2; two++) f.beam(f.at(front(0) - chord * .3f, (two ? 1.0f : -1.0f) * rw * .8f, -rh * .6f), f.at(front(half * .5f) - chord * .32f, (two ? 1.0f : -1.0f) * half * .5f, high(half * .5f)), .11f, .11f, .035f, .035f, c0);

    // ---- tail
    const float tb = S(1), hb = mid(.96f);
    auto fin = [&](float s, float u, float h, float lean, float tall, vec3 col) { return foil(m, fine, f.at(s, u, h), f.at(s - tall * .55f, u + sinf(lean) * tall, h + cosf(lean) * tall), -f.F, f.way(0, cosf(lean), -sinf(lean)), tall * 1.02f, tall * .52f, .09f, col, col); };
    auto stab = [&](float s, float h, float w, float dep, float up) {
        for (int two = 0; two < 2; two++) foil(m, fine, f.at(s, 0, h), f.at(s - w * tmax(.10f, sw * .85f), (two ? 1.0f : -1.0f) * w, h + up * w), -f.F, UP, dep, dep * .55f, .09f, c2, c2 * .94f);
    };
    const vec3 finC = paint == LI_PLAIN || paint == LI_PATCHES ? c0 : c1;
    if (!drone && rot != RO_TANDEM) {
        if (tail == TA_PLAIN || tail == TA_T) {
            fin(tb + ts * 1.25f, 0, hb + rh * fat(.93f) * .5f, 0, ts, finC);
            if (tail == TA_T) stab(tb + ts * .72f, hb + rh * fat(.93f) * .5f + ts * .97f, ts * 1.05f, ts * .62f, 0);
            else stab(tb + ts * 1.05f, hb + rh * fat(.96f) * .3f, ts * 1.18f, ts * .78f, .05f);
        } else if (tail == TA_TWIN) {
            const float w = eng == EN_BODYJET ? rw * .85f : ts * 1.15f;
            for (int two = 0; two < 2; two++) fin(tb + ts * 1.15f, (two ? 1.0f : -1.0f) * w, hb + rh * .12f, (two ? 1.0f : -1.0f) * (eng == EN_BODYJET ? .28f : 0), ts, finC);
            stab(tb + ts * .95f, hb + rh * .05f, tmax(w, ts * 1.15f), ts * .75f, 0);
        } else if (tail == TA_V) {
            for (int two = 0; two < 2; two++) fin(tb + ts * 1.2f, 0, hb + rh * .05f, (two ? 1.0f : -1.0f) * .87f, ts, finC);
        } else if (boom) {
            fin(tb + ts * .5f, 0, mid(1), 0, ts, finC);
            fin(tb + ts * .45f, 0, mid(1), PI, ts * .45f, finC);
            stab(tb + L * .14f, mid(1), ts * 1.0f, ts * .4f, 0);
        }
    }

    // ---- engines
    const float er = v[AI_ESIZE] * .5f, pr = v[AI_BLADE] * .5f;
    auto blade = [&](float r_) { return r_ < .8f ? 2 : r_ < 1.5f ? 3 : 4; };
    auto jet = [&](float s, float u, float h) {
        const float l = er * 4.4f;
        lathe(m, f.at(s, u, h), f.F, { { -l * .5f, er * .60f, c2 * .85f }, { -l * .22f, er * .92f, c2 }, { l * .14f, er * 1.03f, c2 * 1.04f }, { l * .42f, er * 1.0f, STEEL * 1.35f }, { l * .50f, er * .90f, STEEL * 1.2f }, { l * .47f, er * .82f, DARK * 1.6f }, { l * .28f, er * .80f, DARK * 1.4f }, { l * .28f, er * .22f, STEEL * .9f }, { l * .40f, 0, DARK } }, fine ? 18 : 8);
        lathe(m, f.at(s, u, h), f.F, { { -l * .70f, 0, STEEL * .6f }, { -l * .5f, er * .34f, DARK }, { -l * .46f, er * .60f, DARK } }, fine ? 14 : 6);
        if (fine)
            for (int i = 0; i < 14; i++) {
                float a = i * 2 * PI / 14;
                vec3 c = f.at(s + l * .285f, u, h), d = f.way(0, cosf(a), sinf(a)), e = f.way(0, -sinf(a), cosf(a));
                m.quad(c + d * (er * .2f), c + d * (er * .78f) - e * (er * .05f), c + d * (er * .78f) + e * (er * .10f), c + d * (er * .2f) + e * (er * .05f), STEEL * .75f, f.F);
            }
    };
    auto prop = [&](float s, float u, float h, float dir, float hub, vec3 nose) {
        lathe(m, f.at(s, u, h), f.F * dir, { { -hub * .9f, hub, nose }, { 0, hub * .95f, nose }, { hub * .9f, hub * .62f, nose }, { hub * 1.6f, 0, nose } }, fine ? 14 : 6);
        spin.push_back({ f.at(s + dir * hub * .3f, u, h), f.F * dir, pr, tmax(.012f, pr * .15f), blade(pr) });
    };
    if (eng == EN_WINGJET || eng == EN_WINGPROP) {
        int each = tmax(1, ne / 2);
        if (half > rw * 1.05f)
            for (int i = 0; i < each; i++)
                for (int two = 0; two < 2; two++) {
                    float g = two ? 1.0f : -1.0f, u = eng == EN_WINGPROP ? tmax(rw + pr * 1.12f, half * .30f) + i * tmax(pr * 2.15f, half * .2f) : half * (each == 1 ? .34f : lerpf(.30f, .66f, i / (float)(each - 1)));
                    if (u > half) continue;
                    if (eng == EN_WINGJET) {
                        float h = high(u) - er * 1.32f, s = front(u) + er * .7f;
                        jet(s, g * u, h);
                        f.beam(f.at(s + er * 1.1f, g * u, h + er * .95f), f.at(front(u) - depth(u) * .55f, g * u, high(u) - depth(u) * .02f), er * .22f, er * .2f, er * .35f, er * .3f, c2 * .95f);
                    } else {
                        float s = front(u), h = high(u) + depth(u) * .02f;
                        lathe(m, f.at(s, g * u, h), f.F, { { -depth(u) * .8f, er * .15f, c2 * .95f }, { -depth(u) * .3f, er * .85f, c2 }, { er * 1.2f, er, c2 }, { er * 2.3f, er * .7f, c1 }, { er * 2.35f, 0, c1 } }, fine ? 14 : 7);
                        prop(s + er * 2.5f, g * u, h, 1, er * .42f, STEEL);
                    }
                }
        if (ne % 2 && ne > 1 && eng == EN_WINGJET) jet(tb + er * 2, 0, hb + rh * fat(.9f) + er * .8f);
    } else if (eng == EN_TAILJET) {
        for (int two = 0; two < tmin(2, tmax(1, ne)); two++) {
            float t = .77f, g = two ? 1.0f : -1.0f, h = mid(t) + rh * .32f, u = rw * fat(t) + er * 1.15f;
            if (ne == 1) jet(S(t), 0, mid(t) + rh * fat(t) + er * 1.1f);
            else jet(S(t), g * u, h), f.beam(f.at(S(t) + er * .6f, g * rw * fat(t) * .6f, h), f.at(S(t) + er * .6f, g * (u - er * .5f), h), er * 1.8f, er * 1.6f, er * .3f, er * .3f, c2);
        }
        if (ne > 2) jet(tb + er * 1.5f, 0, hb + rh * fat(.93f) + er * .9f);
    } else if (eng == EN_BODYJET) {
        for (int i = 0; i < tmin(2, ne); i++) {
            float u = ne > 1 ? (i ? 1 : -1) * rw * fat(1) * .5f : 0, e = ne > 1 ? tmin(rw * fat(1) * .52f, rh * fat(1) * .95f) : tmin(rw, rh) * fat(1) * 1.02f;
            lathe(m, f.at(tb, u, mid(1)), f.F, { { -e * 1.15f, e * .74f, STEEL * .45f }, { -e * .4f, e * .95f, STEEL * .6f }, { e * .3f, e * 1.0f, STEEL * .6f } }, fine ? 16 : 8);
            lathe(m, f.at(tb, u, mid(1)), f.F, { { -e * .3f, 0, V(.30f, .17f, .10f) }, { -e * .3f, e * .7f, DARK }, { -e * 1.15f, e * .72f, DARK } }, fine ? 16 : 8);
        }
        for (int two = 0; two < 2; two++) { // where the air goes in
            float g = two ? 1.0f : -1.0f, s = S(nf + .10f), u = rw * 1.05f, w = rw * .32f, h = rh * .55f, y = -rh * .10f;
            f.beam(f.at(s, g * u, y), f.at(S(.72f), g * rw * .62f, y), w * 2, w * 1.2f, h * 2, h * 1.5f, c0 * .97f);
            m.quad(f.at(s + .02f, g * u - w * .82f, y - h * .84f), f.at(s + .02f, g * u + w * .82f, y - h * .84f), f.at(s + .02f, g * u + w * .82f, y + h * .84f), f.at(s + .02f, g * u - w * .82f, y + h * .84f), DARK, f.F);
        }
    } else if (eng == EN_NOSE) {
        float t = nf * .22f, hub = tmin(rw, rh) * fat(t) * .55f;
        prop(S(0) + hub * .3f, 0, mid(t), 1, hub, c1);
        if (fine)
            for (int two = 0; two < 2; two++) { // openings for the air, and exhausts
                patch(nf * .10f, nf * .24f, two ? 150.0f : 0.0f, two ? 180.0f : 30.0f, DARK, 1.2f);
                bar(m, f.at(S(nf * .8f), (two ? 1.0f : -1.0f) * rw * .6f, -rh * .7f), f.at(S(nf * 1.05f), (two ? 1.0f : -1.0f) * rw * .75f, -rh * 1.12f), rh * .06f, 6, STEEL * .6f);
            }
    } else if (eng == EN_PUSH)
        prop(tb - .02f, 0, mid(1), -1, tmax(.03f, tmin(rw, rh) * fat(1) * 1.1f), c1);

    // ---- rotors
    if (rot == RO_ONE || rot == RO_TANDEM) {
        const int n = pr * 2 > 13 ? 5 : pr * 2 > 9.5f ? 4 : pr < .3f ? 2 : 3;
        for (int k = 0; k < (rot == RO_TANDEM ? 2 : 1); k++) {
            float t = rot == RO_TANDEM ? k ? .90f : .12f : boom ? bEnd * .62f : .42f, s = S(t), base = mid(t) + rh * fat(t) * .9f, up = rot == RO_TANDEM ? k ? rh * 1.5f : rh * .7f : rh * .42f, h = base + up;
            if (rot == RO_TANDEM) f.beam(f.at(s - rh * .25f, 0, base - rh * .3f), f.at(s, 0, h), rh * (k ? 1.9f : 1.3f), rh * .9f, rw * .8f, rw * .4f, c0);
            else {
                hull(f, { { s - rh * 2.1f, base + up * .15f, rw * .30f, rw * .1f }, { s - rh * 1.2f, base + up * .55f, rw * .55f, rw * .15f }, { s + rh * .35f, base + up * .6f, rw * .55f, rw * .15f }, { s + rh * .9f, base + up * .1f, rw * .4f, rw * .1f } }, {}, base - rh * .25f, paint == LI_BELLY ? c0 : c1);
                if (fine)
                    for (int two = 0; two < 2; two++) m.tube(f.at(s - rh * 1.3f, (two ? 1.0f : -1.0f) * rw * .3f, base + up * .3f), f.at(s - rh * 1.95f, (two ? 1.0f : -1.0f) * rw * .5f, base + up * .42f), rh * .13f, rh * .15f, 9, DARK * 1.5f);
            }
            m.tube(f.at(s, 0, base), f.at(s, 0, h + pr * .03f), tmax(.02f, pr * .018f), tmax(.02f, pr * .018f), fine ? 8 : 5, STEEL * .6f);
            m.tube(f.at(s, 0, h + pr * .012f), f.at(s, 0, h + pr * .045f), pr * .045f, pr * .03f, fine ? 10 : 6, STEEL * .5f);
            spin.push_back({ f.at(s, 0, h + pr * .028f), UP, pr, pr * .062f, n });
        }
    } else if (drone) {
        int n = rot == RO_FOUR ? 4 : 6;
        float reach = tmax(pr * (n == 4 ? 1.55f : 2.15f), rw + pr * 1.05f);
        for (int i = 0; i < n; i++) {
            float a = PI / n + i * 2 * PI / n;
            vec3 p = f.at(cosf(a) * reach, sinf(a) * reach, rh * .35f);
            f.beam(f.at(cosf(a) * rw * .5f, sinf(a) * rw * .5f, 0), p, rh * .42f, rh * .34f, rh * .34f, rh * .28f, c0 * .92f);
            m.tube(p - UP * (rh * .4f), p + UP * (rh * .55f), pr * .13f, pr * .12f, fine ? 12 : 6, STEEL * .5f);
            spin.push_back({ p + UP * (rh * .68f), UP, pr, pr * .17f, 2 });
        }
        if (fine) { // a camera hangs under it
            m.ball(f.at(L * .28f, 0, -rh * 1.25f), V(rh * .55f, rh * .55f, rh * .55f), 12, 8, DARK * 1.5f, 0, 1, .2f);
            m.tube(f.at(L * .28f + rh * .4f, 0, -rh * 1.3f), f.at(L * .28f + rh * .68f, 0, -rh * 1.34f), rh * .26f, rh * .28f, 10, GL);
            m.tube(f.at(L * .28f, 0, -rh * .5f), f.at(L * .28f, 0, -rh * 1.1f), rh * .16f, rh * .16f, 6, STEEL * .5f);
        }
    }
    if (boom && rot == RO_ONE) {
        float rr = pr * .19f;
        vec3 c = f.at(tb + rr * .1f, rw * .2f + rr * .12f, mid(1) + ts * .32f);
        m.tube(c - f.R * (rr * .35f), c + f.R * (rr * .1f), rr * .12f, rr * .10f, 8, STEEL * .6f);
        spin.push_back({ c, f.R, rr, rr * .17f, pr > 6 ? 4 : 2 });
    }

    // ---- what it stands on
    float under = -rh; // the lowest that must not touch the ground
    if (eng == EN_NOSE) under = tmin(under, mid(nf * .22f) - pr - .12f);
    if (eng == EN_WINGPROP) under = tmin(under, high(half * .3f) - pr - .3f);
    if (eng == EN_WINGJET) under = tmin(under, wh - er * 2.6f - er * .35f);
    const float wr = .085f * powf(L, .48f), g1 = under - wr * .7f - (stand == ST_SKIDS ? rh * .1f : .05f);
    auto leg = [&](float s, float u, float in, float h, float r_, int pairs) {
        for (int i = 0; i < pairs; i++) f.wheel(s + (i - (pairs - 1) * .5f) * r_ * 2.2f, u, g1 + r_, r_, r_ * .55f, u < 0 ? -1.0f : 1.0f, STEEL, RUN_TIRES);
        bar(m, f.at(s, u, g1 + r_), f.at(s + r_ * .2f, in, h), r_ * .16f, fine ? 6 : 4, STEEL);
        if (pairs > 1) f.brick(s - r_ * 2.2f, s + r_ * 2.2f, u - r_ * .12f, u + r_ * .12f, g1 + r_ * .85f, g1 + r_ * 1.15f, STEEL * .8f);
    };
    if (stand == ST_WHEELS || stand == ST_TAILWHEEL) {
        const bool tailw = stand == ST_TAILWHEEL;
        float ms = tailw ? L * .20f : -L * .05f, mu = tmax(rw * 1.25f, tmin(half * .22f, L * .10f)), mh = half > mu && wings != WI_HIGH ? high(mu) : -rh * .6f;
        for (int two = 0; two < 2; two++) {
            float g = two ? 1.0f : -1.0f;
            if (L > 30)
                for (int e = 0; e < 2; e++) leg(ms, g * (mu + e * wr * 1.25f), g * mu, mh, wr, L > 55 ? 3 : 2);
            else leg(ms, g * mu, g * (wings == WI_HIGH ? rw * .6f : mu * .95f), mh, wr, 1);
        }
        if (tailw) {
            f.wheel(tb + L * .06f, 0, g1 + (mid(.94f) - rh * fat(.94f) - g1) * .5f, wr * .42f, wr * .3f, 1, STEEL, RUN_TIRES);
            bar(m, f.at(tb + L * .06f, 0, g1 + (mid(.94f) - rh * fat(.94f) - g1) * .5f), f.at(tb + L * .085f, 0, mid(.92f)), wr * .1f, 4, STEEL);
        } else
            for (int two = 0; two < (L > 25 ? 2 : 1); two++) leg(S(tmax(nf * .75f, .07f)), L > 25 ? (two ? .28f : -.28f) * wr * 1.6f : 0, 0, mid(nf * .8f), wr * .82f, 1);
    } else if (stand == ST_FLOATS) {
        float fr = tmax(.07f * L, .12f), u = tmax(rw * 1.5f, fr * 2), y = tmin(under + fr * .5f, -rh - fr * .7f), a = -L * .30f, b = L * .46f;
        for (int two = 0; two < 2; two++) {
            Fab w = f;
            w.o = f.at(0, (two ? 1.0f : -1.0f) * u, y - fr * 1.4f);
            hull(w, { { a, fr * .9f, fr * .28f, fr * .1f }, { a + L * .22f, fr * 1.35f, fr * .5f, fr * .2f }, { b - L * .20f, fr * 1.4f, fr * .52f, fr * .22f }, { b - L * .05f, fr * 1.25f, fr * .36f, fr * .16f }, { b, fr * 1.05f, fr * .10f, fr * .03f } }, {}, fr * .25f, c2);
            for (int e = 0; e < 2; e++) {
                float s = e ? L * .22f : -L * .06f;
                bar(m, f.at(s, (two ? 1.0f : -1.0f) * u, y - fr * .1f), f.at(s - .1f, (two ? 1.0f : -1.0f) * rw * .7f, -rh * .6f), .03f, 5, STEEL);
                bar(m, f.at(s, (two ? 1.0f : -1.0f) * u, y - fr * .1f), f.at(s, (two ? -1.0f : 1.0f) * rw * .7f, -rh * .75f), .02f, 4, STEEL);
            }
        }
        for (int e = 0; e < 2; e++) bar(m, f.at(e ? L * .22f : -L * .06f, -u, y), f.at(e ? L * .22f : -L * .06f, u, y), .025f, 5, STEEL);
    } else if (stand == ST_SKIDS) {
        float a = drone ? -L * .3f : S(bEnd + tf * .2f), b = drone ? L * .3f : S(nf * .25f), y = -rh - tmax(rh * .5f, rw * .35f), u = rw * (drone ? 1.0f : 1.05f), k = tmax(.004f, rw * .035f);
        for (int two = 0; two < 2; two++) {
            float g = two ? 1.0f : -1.0f;
            bar(m, f.at(a, g * u, y), f.at(b, g * u, y), k, fine ? 7 : 4, STEEL * .5f);
            bar(m, f.at(b, g * u, y), f.at(b + (b - a) * .10f, g * u, y + (b - a) * .07f), k, fine ? 7 : 4, STEEL * .5f);
            for (int e = 0; e < 2; e++) bar(m, f.at(lerpf(a, b, e ? .78f : .2f), g * u, y), f.at(lerpf(a, b, e ? .72f : .26f), g * rw * .45f, -rh * .8f), k, fine ? 6 : 4, STEEL * .5f);
        }
    }

    // ---- set down on 0
    if (there)
        for (const Spin& s : spin) blades(m, fine, s, r(0, 6.28f), DARK * 1.5f, V(.85f, .72f, .25f));
    float lo = 1e9f;
    for (const Vtx& t : m.v) lo = tmin(lo, t.p[1]);
    for (Vtx& t : m.v) t.p[1] -= lo;
    out.v.insert(out.v.end(), m.v.begin(), m.v.end());
    if (!tell) return;
    for (Spin& s : spin) s.c.y -= lo;
    tell->spin = spin;
    const float u = tmax(half, rw);
    for (int two = 0; two < 2; two++) tell->tip[two] = f.at(half > rw ? front(half) - tipC * .5f : 0, (two ? 1.0f : -1.0f) * u, (half > rw ? high(half) : 0) - lo);
    tell->tail = f.at(tb, 0, hb + ts * (tail == TA_NONE || drone ? 0 : 1.0f) - lo);
}
static void aircraft(const Made& q, Mold& m, bool fine) { craft(q, m, fine, 0); }

// ---- balloons, airships and what else floats
static const char* const FLOATERS[] = { "hot air balloon", "airship", "gas balloon", "toy balloons", "kite", "parachute", "sky lantern", "flying saucer" };
static const char* const PATTERNS[] = { "plain", "stripes", "rings", "zigzag", "checks", "spiral", "rainbow" };
enum { FL_HOTAIR, FL_SHIP, FL_GAS, FL_TOY, FL_KITE, FL_CHUTE, FL_LANTERN, FL_SAUCER };
enum { PA_PLAIN, PA_STRIPES, PA_RINGS, PA_ZIGZAG, PA_CHECKS, PA_SPIRAL, PA_RAINBOW };
enum { BA_KIND, BA_SIZE, BA_TALL, BA_GORES, BA_PUFF, BA_PATTERN, BA_BANDS, BA_ROPE, BA_BASKET, BA_MANY, BA_PEOPLE, BA_LIT, BA_ANY, BA_FINS, BA_WIND };
static const Knob BALLOON[] = {
    { "kind", 0, 7, 1, 0, FLOATERS },
    { "size, m", .2f, 250, .1f, 0, 0 },
    { "tall or long", .1f, 8, .01f, 0, 0 },
    { "strips of cloth", 6, 36, 1, "cloth", 0 },
    { "they bulge", 0, 1, .01f, 0, 0 },
    { "pattern", 0, 6, 1, 0, PATTERNS },
    { "how many times", 1, 16, 1, 0, 0 },
    { "ropes, m", 0, 80, .1f, "what hangs from it", 0 },
    { "basket or cabin, m", 0, 40, .1f, 0, 0 },
    { "how many", 1, 60, 1, 0, 0 },
    { "people", 0, 6, 1, 0, 0 },
    { "lit from inside", 0, 1, 1, "looks", NOYES },
    { "comes in any color", 0, 1, .01f, 0, 0 },
    { "fins", 0, 2, .01f, 0, 0 },
    { "pushed by the wind", 0, 1, .01f, 0, 0 },
};
static vec3 rgbOf(u32 c) { return V((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f); }
static vec3 rainbow(float t) {
    static const u32 C[7] = { 0xc83228, 0xe07a24, 0xe8c234, 0x4c9a48, 0x2f7cba, 0x3c4a9c, 0x7c3c8c };
    return rgbOf(C[((int)floorf(t * 7) % 7 + 7) % 7]);
}
static void person(Mold& m, bool fine, vec3 p, float h, Rng& r) { // from the feet up; whoever it is, from afar
    static const u32 C[] = { 0x8c3a30, 0x2f5c8c, 0x4c6b48, 0xc8a03c, 0x6c4c7c, 0xd6d0c0, 0x34363c, 0xb8642c };
    vec3 coat = rgbOf(C[(int)(r() * 7.99f)]), skin = mix(V(.42f, .28f, .20f), V(.86f, .68f, .55f), r()), hair = V(.18f, .13f, .09f) * r(.6f, 2.4f);
    m.tube(p, p + UP * (h * .48f), h * .09f, h * .08f, fine ? 7 : 4, V(.20f, .21f, .26f), false);
    m.tube(p + UP * (h * .46f), p + UP * (h * .82f), h * .10f, h * .12f, fine ? 8 : 4, coat);
    m.ball(p + UP * (h * .92f), V(h * .062f, h * .08f, h * .062f), fine ? 8 : 5, fine ? 6 : 3, skin, 0, 1, .1f);
    if (fine) {
        m.ball(p + UP * (h * .945f), V(h * .068f, h * .066f, h * .068f), 8, 4, hair, 0, 1, .1f);
        float a = r(0, 6.28f), up = r(-.25f, .2f);
        for (int two = 0; two < 2; two++) {
            vec3 d = round_(a + two * PI);
            bar(m, p + UP * (h * .78f) + d * (h * .11f), p + UP * (h * (.62f + up * (two ? 1 : .4f))) + d * (h * .24f), h * .032f, 5, coat * .9f);
        }
    }
}
static void basketAt(Mold& m, bool fine, vec3 p, float w, float h, vec3 col, int people, Rng& r) { // woven, open at the top. p: the middle of its floor
    const int rows = fine ? 9 : 1, n = fine ? 7 : 1;
    const float t = w * .035f;
    for (int s = 0; s < 4; s++) {
        vec3 d = round_(s * PI / 2), e = round_(s * PI / 2 + PI / 2);
        for (int j = 0; j < rows; j++)
            for (int i = 0; i < n; i++) {
                float a0 = lerpf(-.5f, .5f, i / (float)n) * w, a1 = lerpf(-.5f, .5f, (i + 1) / (float)n) * w, h0 = h * j / rows, h1 = h * (j + 1) / rows, o = w * .5f + ((i + j) & 1 && fine ? t * .5f : 0);
                m.quad(p + d * o + e * a0 + UP * h0, p + d * o + e * a1 + UP * h0, p + d * o + e * a1 + UP * h1, p + d * o + e * a0 + UP * h1, col * ((i + j) & 1 ? 1.08f : .84f), d);
            }
        m.quad(p + d * (w * .5f - t) - e * (w * .5f), p + d * (w * .5f - t) + e * (w * .5f), p + d * (w * .5f - t) + e * (w * .5f) + UP * h, p + d * (w * .5f - t) - e * (w * .5f) + UP * h, col * .55f, -d);
        brick(m, p + d * (w * .5f) + UP * h, e * (w * .53f), UP * (w * .035f), d * (w * .045f), V(.32f, .20f, .12f));
        if (fine) brick(m, p + d * (w * .505f) + UP * (h * .05f), e * (w * .52f), UP * (w * .03f), d * (w * .02f), V(.32f, .20f, .12f));
    }
    brick(m, p + UP * (t * .5f), V(w * .5f, 0, 0), UP * (t * .5f), V(0, 0, w * .5f), col * .6f);
    for (int i = 0; i < people; i++) {
        float a = i * 2 * PI / tmax(1, people) + .6f, d = people > 1 ? w * .26f : 0;
        person(m, fine, p + round_(a) * d + UP * t, tmin(1.75f, h * 1.75f) * r(.93f, 1.05f), r);
    }
}
// The cloth: a line turned round an axis, in strips that bulge, colored by strip and height.
struct Cloth {
    const Made& q;
    vec3 c0, c1;
    int gores;
    float puff;
    bool lit;
    vec3 at(int g, float t) const { // t: 0 at the lower end, 1 at the upper
        const int k = (int)q.v[BA_PATTERN], n = (int)q.v[BA_BANDS];
        const float turn = (g + .5f) / gores;
        bool second = false;
        if (k == PA_RAINBOW) return rainbow(n > 7 ? turn * tmax(1, n / 7) : t * .999f);
        if (k == PA_STRIPES) second = ((int)(turn * n * 2) & 1) != 0;
        if (k == PA_RINGS) second = ((int)(t * n * 2) & 1) != 0;
        if (k == PA_ZIGZAG) second = fmodf(t * n + (g & 1 ? .25f : 0) + 1, 1) < .5f;
        if (k == PA_CHECKS) second = (((int)(turn * n * 2) + (int)(t * n)) & 1) != 0;
        if (k == PA_SPIRAL) second = fmodf(t * 1.6f + turn * n, 1) < .5f;
        return second ? c1 : c0;
    }
};
static void cloth(Mold& m, bool fine, const Cloth& k, vec3 o, vec3 ax, const std::vector<vec3>& line, vec3 lean = V(0, 0, 0)) { // line: radius, along, its place from 0 to 1
    vec3 x = norm(fabsf(ax.y) < .9f ? cross(UP, ax) : V(1, 0, 0)), y = cross(ax, x);
    const int per = fine ? 3 : 1, n = k.gores * per;
    auto P = [&](const vec3& l, int i) {
        float a = 2 * PI * i / n, s = fine ? sinf(PI * (i % per) / per) : 0, b = 1 + k.puff * s * PI * .32f / k.gores * 2.2f;
        return o + ax * l.y + (x * cosf(a) + y * sinf(a)) * (l.x * b) + lean * (l.z * l.z);
    };
    const bool was = m.glow;
    const int pat = (int)k.q.v[BA_PATTERN], times_ = (int)k.q.v[BA_BANDS];
    if (pat == PA_ZIGZAG || pat == PA_SPIRAL) { // here the rows run along the pattern, so that its edges are straight
        const int each = pat == PA_ZIGZAG ? tmax(1, 12 / times_) : tmax(2, 10 / times_), all = pat == PA_ZIGZAG ? each * 2 * times_ : 24;
        const float dt = 1.0f / all, slope = pat == PA_SPIRAL ? each * 2.0f * times_ / n : 0; // in rows
        auto along = [&](int g, int i) {
            float a = i / (float)per, z = pat == PA_ZIGZAG ? fabsf(fmodf(a, 2) - 1) * each * .9f : 0;
            return clampf((g + z - slope * i) * dt, 0, 1);
        };
        auto on = [&](float t) {
            float u = t * (line.size() - 1);
            int j = tmin((int)u, (int)line.size() - 2);
            return mix(line[j], line[j + 1], u - j);
        };
        for (int i = 0; i < n; i++)
            for (int g = -each * 2; g < all + (int)ceilf(slope * n) + each; g++) {
                float t00 = along(g, i), t01 = along(g, i + 1), t10 = along(g + 1, i), t11 = along(g + 1, i + 1);
                if (t10 - t00 < 1e-5f && t11 - t01 < 1e-5f) continue;
                vec3 a = on(t00), b = on(t01), c = on(t10), d = on(t11), hi = (c + d) * .5f, lo = (a + b) * .5f;
                if (hi.y - lo.y < 1e-5f) hi.y = lo.y + 1e-5f;
                float am = 2 * PI * (i + .5f) / n, tm = (hi.z + lo.z) * .5f;
                vec3 col = (g + each * 4) / each & 1 ? k.c1 : k.c0, out = (x * cosf(am) + y * sinf(am)) * (hi.y - lo.y) - ax * (hi.x - lo.x);
                if (k.lit) m.glow = true, col = mix(col, V(1, .82f, .5f), .22f) * lerpf(1.0f, .42f, smooth(0, 1, tm));
                if (t11 - t01 > 1e-5f) m.tri(P(a, i), P(b, i + 1), P(d, i + 1), col, out);
                if (t10 - t00 > 1e-5f) m.tri(P(a, i), P(d, i + 1), P(c, i), col, out);
            }
        m.glow = was;
        return;
    }
    for (size_t j = 0; j + 1 < line.size(); j++)
        for (int i = 0; i < n; i++) {
            const vec3 &a = line[j], &b = line[j + 1];
            float am = 2 * PI * (i + .5f) / n, tm = (a.z + b.z) * .5f;
            vec3 col = k.at(i / per, tm), out = (x * cosf(am) + y * sinf(am)) * (b.y - a.y) - ax * (b.x - a.x);
            if (k.lit) m.glow = true, col = mix(col, V(1, .82f, .5f), .22f) * lerpf(1.0f, .42f, smooth(0, 1, tm)); // the flame is at the bottom
            if (a.x > 1e-4f) m.tri(P(a, i), P(a, i + 1), P(b, i + 1), col, out);
            if (b.x > 1e-4f) m.tri(P(a, i), P(b, i + 1), P(b, i), col, out);
        }
    m.glow = was;
}
static void fitted(Mold& m) { // nothing reaches farther than 950 m; what would is made smaller as a whole
    float far_ = 0;
    for (const Vtx& t : m.v)
        for (float x : t.p) far_ = tmax(far_, fabsf(x));
    if (far_ <= 950) return;
    for (Vtx& t : m.v)
        for (float& x : t.p) x *= 950 / far_;
}
static void balloon(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    Mold m;
    m.keep = out.keep;
    Rng r(q.seed);
    const int kind = (int)v[BA_KIND], many = (int)v[BA_MANY];
    const float R = v[BA_SIZE] * .5f, tall = v[BA_TALL], rope = v[BA_ROPE], bw = v[BA_BASKET], wind = v[BA_WIND];
    const bool lit = v[BA_LIT] > .5f;
    static const u32 ANY[][2] = { { 0xc83c30, 0xf0c040 }, { 0x2f6cae, 0xf2ead8 }, { 0xe8a428, 0xb8322c }, { 0x3c8c58, 0xf0d868 }, { 0x6c3c88, 0xe890a8 }, { 0xe06c2c, 0x34487c }, { 0xd84c78, 0xf6e6d4 }, { 0x2c9c9c, 0xf08848 }, { 0xf0ece0, 0xc03838 }, { 0x26365c, 0xe8b440 } };
    Cloth k = { q, q.c[0], q.c[1], (int)v[BA_GORES], v[BA_PUFF], lit };
    if ((int)v[BA_PATTERN] == PA_ZIGZAG) k.gores += k.gores & 1; // up and down come in pairs
    Rng own(q.seed, 31);
    if (q.seed != 7 && own() < v[BA_ANY]) { // the one in the catalog has the colors it says
        int i = (int)(own() * 9.99f);
        k.c0 = rgbOf(ANY[i][0]);
        k.c1 = rgbOf(ANY[i][1]);
    }
    if (q.seed != 7) k.c0 = k.c0 * own(.84f, .96f), k.c1 = k.c1 * own(.84f, .96f); // no two have faded alike
    const vec3 wick = q.c[2], ROPE = V(.55f, .48f, .36f), STEEL = V(.55f, .56f, .58f);
    std::vector<vec3> line;
    const int rows = fine ? 24 : 9;
    if (kind == FL_HOTAIR) {
        const float H = 2 * R * tall, mouth = R * .17f, k1 = .62f, yc = H - R * 1.0f * tmin(1.0f, tall), rv = H - yc, a0 = -.62f; // the ball above, then straight in to the mouth
        const float rj = R * cosf(a0), yj = yc + rv * sinf(a0);
        for (int i = 0; i <= rows; i++) {
            float t = i / (float)rows;
            vec3 p;
            if (t < k1 * .6f) {
                float s = t / (k1 * .6f);
                p = V(lerpf(mouth, rj, s) + R * .10f * sinf(PI * s), lerpf(0, yj, s), 0);
            } else {
                float s = (t - k1 * .6f) / (1 - k1 * .6f), a = lerpf(a0, PI * .5f, s);
                p = V(R * cosf(a), yc + rv * sinf(a), 0);
            }
            p.z = p.y / H;
            if (i == rows) p.x = 0;
            line.push_back(p);
        }
        const float bh = bw * .85f, y0 = bh + rope;
        cloth(m, fine, k, V(0, y0, 0), UP, line, V(wind * R * .5f, 0, 0));
        if (bw > .05f) {
            basketAt(m, fine, V(0, 0, 0), bw, bh, wick, (int)v[BA_PEOPLE], r);
            const int n = fine ? 12 : 4;
            for (int i = 0; i < n; i++) {
                float a = 2 * PI * (i + .5f) / n, c = tmax(fabsf(cosf(a)), fabsf(sinf(a)));
                bar(m, round_(a) * (bw * .5f / c) + UP * bh, round_(a) * mouth + UP * y0, fine ? .012f : .02f, 3, ROPE);
            }
            const float by = bh + tmin(rope * .55f, 1.2f); // the burner, on a frame
            for (int i = 0; i < 4; i++) bar(m, round_(PI / 4 + i * PI / 2) * (bw * .66f) + UP * bh, round_(PI / 4 + i * PI / 2) * (bw * .30f) + UP * by, .028f, 5, V(.32f, .20f, .12f));
            for (int i = 0; i < 4; i++) bar(m, round_(PI / 4 + i * PI / 2) * (bw * .30f) + UP * by, round_(PI / 4 + (i + 1) * PI / 2) * (bw * .30f) + UP * by, .022f, 5, STEEL);
            for (int two = 0; two < 2; two++) m.tube(V(two ? .16f : -.16f, by - .1f, 0) * tmin(1.0f, bw), V(two ? .16f : -.16f, by + .28f, 0) * 1.0f, bw * .06f, bw * .085f, fine ? 9 : 5, STEEL * .8f, false);
            if (lit) {
                m.glow = true;
                m.tube(V(0, by + .2f, 0), V(0, by + tmin(rope + mouth * 2, 2.6f), 0), bw * .11f, 0, fine ? 9 : 5, V(1, .86f, .45f), false);
                m.tube(V(0, by + .2f, 0), V(0, by + tmin(rope + mouth, 1.3f), 0), bw * .07f, 0, fine ? 7 : 4, V(.75f, .88f, 1), false);
                m.glow = false;
            }
        }
        if (fine) lathe(m, V(0, y0, 0), UP, { { -mouth * .55f, mouth * 1.10f, k.c1 * .8f }, { 0, mouth, k.c1 * .8f } }, 24); // the skirt
    } else if (kind == FL_GAS) {
        const float bh = bw * .85f, y0 = bh + rope, rv = R * tall;
        for (int i = 0; i <= rows; i++) {
            float a = -PI / 2 + PI * i / rows;
            line.push_back(V(tmax(i == 0 ? R * .06f : 0, R * cosf(a)) * (1 - .10f * (1 - sinf(a)) * .5f), rv * (1 + sinf(a)), i / (float)rows));
        }
        line.back().x = 0;
        cloth(m, fine, k, V(0, y0, 0), UP, line);
        m.tube(V(0, y0 - R * .22f, 0), V(0, y0 + R * .02f, 0), R * .045f, R * .07f, fine ? 10 : 5, k.c0 * .85f, false);
        const int n = fine ? 16 : 6, rn = 9;
        for (int i = 0; i < n; i++) { // the net, and the lines down to a ring
            auto P = [&](float s, float t) {
                float a = -PI / 2 + PI * t, w = 2 * PI * s / n;
                return V(0, y0 + rv * (1 + sinf(a)), 0) + round_(w) * (R * cosf(a) * (1 - .05f * (1 - sinf(a))) * 1.012f);
            };
            if (fine)
                for (int j = 5; j < rn; j++)
                    for (int two = 0; two < 2; two++) bar(m, P(i + (j & 1) * .5f, j / (float)rn), P(i + (j & 1) * .5f + (two ? .5f : -.5f), (j + 1) / (float)rn), .008f + R * .0012f, 3, ROPE * .8f);
            bar(m, P(i + .5f, .52f), round_(2 * PI * (i + .5f) / n) * (bw * .4f) + UP * (bh + rope * .35f), .008f + R * .001f, 3, ROPE * .8f);
        }
        if (bw > .05f) {
            basketAt(m, fine, V(0, 0, 0), bw, bh, wick, (int)v[BA_PEOPLE], r);
            for (int i = 0; i < 8; i++) {
                bar(m, round_(i * PI / 4) * (bw * .4f) + UP * (bh + rope * .35f), round_((i + 1) * PI / 4) * (bw * .4f) + UP * (bh + rope * .35f), .025f, 5, V(.32f, .20f, .12f));
                bar(m, round_(PI / 4 + (i / 2) * PI / 2) * (bw * .68f) + UP * bh, round_(i * PI / 4) * (bw * .4f) + UP * (bh + rope * .35f), .012f, 3, ROPE);
            }
            for (int i = 0; i < tmin(many, 16); i++) { // sand to throw out
                float a = 2 * PI * (i + .5f) / tmin(many, 16), c = tmax(fabsf(cosf(a)), fabsf(sinf(a)));
                m.ball(round_(a) * (bw * .57f / c) + UP * (bh * .62f), V(bw * .07f, bw * .12f, bw * .07f), fine ? 8 : 5, fine ? 5 : 3, V(.62f, .54f, .40f), .1f, q.seed + i, .2f);
            }
        }
    } else if (kind == FL_SHIP) {
        const float L = 2 * R, w = R / tall, cl = tmin(bw, L * .6f), ch = clampf(cl * .3f, w * .12f, tmin(w * .5f, 3.2f)), fin = v[BA_FINS] * w * 1.05f; // R: half its length
        for (int i = 0; i <= rows; i++) { // from the tail to the nose
            float t = .5f - .5f * cosf(PI * i / rows), x = 2 * t - 1, a = x > 0 ? powf(tmax(0.0f, 1 - powf(x, 2.3f)), .52f) : powf(tmax(0.0f, 1 - powf(-x, 1.9f)), .80f);
            line.push_back(V(w * a, L * (t - .5f), t));
        }
        const float y = tmax(w + ch * .9f + rope, fin * .75f + w * .8f);
        cloth(m, fine, k, V(0, y, 0), V(0, 0, -1), line);
        Fab f(m, fine, q.seed, 0);
        if (fin > .02f)
            for (int i = 0; i < 4; i++) {
                float a = i * PI / 2 + (tall > 4.5f ? 0 : PI / 4), at = -L * .5f + L * .20f;
                vec3 d = f.way(0, cosf(a), sinf(a)), up = f.way(0, -sinf(a), cosf(a)), o = f.at(0, 0, y);
                foil(m, fine, o + f.F * at + d * (w * .52f), o + f.F * (at - fin * .5f) + d * (w * .62f + fin), -f.F, up, L * .16f, L * .095f, .05f, i & 1 ? k.c1 : k.c0, k.c1);
            }
        m.tube(f.at(L * .5f - w * .10f, 0, y), f.at(L * .5f + w * .05f, 0, y), w * .16f, w * .05f, fine ? 12 : 6, STEEL);
        if (cl > .05f) {
            const float s0 = L * .06f - cl * .5f, y1 = y - w * .99f - rope, cw = ch * .55f;
            hull(f, { { s0, y1 + ch * .1f, cw * .6f, ch * .1f }, { s0 + cl * .15f, y1 + ch * .1f, cw, ch * .12f }, { s0 + cl * .85f, y1 + ch * .1f, cw, ch * .12f }, { s0 + cl, y1 - ch * .1f, cw * .5f, ch * .1f } }, {}, y1 - ch * .8f, wick);
            const int nw = fine ? tmax(3, tmin(18, (int)(cl / tmax(.8f, ch * .5f)))) : 1;
            m.glow = lit;
            for (int i = 0; i < nw; i++) f.both(lerpf(s0 + cl * .16f, s0 + cl * .84f, (i + .12f) / nw), lerpf(s0 + cl * .16f, s0 + cl * .84f, (i + .88f) / nw), cw * .98f, cw * 1.03f, y1 - ch * .38f, y1 - ch * .08f, lit ? LAMP : GLASS * .8f);
            m.glow = false;
            for (int i = 0; i < tmin(many, 8); i++) { // engines on struts
                int pair = i / 2, pairs = (tmin(many, 8) + 1) / 2;
                float g = i & 1 ? 1.0f : -1.0f, s = pairs < 2 ? s0 + cl * .2f : lerpf(-L * .26f, L * .22f, pair / (float)(pairs - 1)), e = tmax(.18f, w * .07f), u = pairs < 2 ? cw + e * 3 : w * .80f, h = pairs < 2 ? y1 - ch * .3f : y - w * .85f;
                lathe(m, f.at(s, g * u, h), f.F, { { -e * 3, e * .2f, STEEL * .8f }, { -e, e, wick }, { e * 1.5f, e, wick }, { e * 2.4f, e * .4f, STEEL }, { e * 2.5f, 0, STEEL } }, fine ? 12 : 6);
                f.beam(f.at(s, g * u, h), pairs < 2 ? f.at(s, g * cw * .8f, h) : f.at(s, g * w * .55f, y - w * .72f), e * .7f, e * .7f, e * .25f, e * .25f, STEEL);
                blades(m, fine, { f.at(s - e * 3.1f, g * u, h), -f.F, e * 3.2f, e * .5f, 3 }, r(0, 6), V(.20f, .17f, .14f), V(.75f, .66f, .3f));
            }
        }
    } else if (kind == FL_TOY) {
        const float hold = tmax(rope, R * 3);
        for (int i = 0; i < many; i++) {
            float a = i * GOLD, d = sqrtf(i + .3f) * R * 1.05f, h = hold + R * 1.6f * sqrtf(tmax(0.0f, many - i * .8f)) * .8f + r(-.4f, .4f) * R, s = r(.88f, 1.06f);
            vec3 c = round_(a) * d + UP * h + V(wind * (h + R) * .5f, -wind * h * .12f, 0), up = norm(c + UP * hold * .3f);
            static const u32 C[] = { 0xd03a34, 0x2f78c4, 0xf0c038, 0x48a050, 0xe87830, 0x9c4cb0, 0xf08cb0, 0x38b0b8 };
            vec3 col = r() < v[BA_ANY] ? rgbOf(C[(int)(r() * 7.99f)]) : i & 1 && (int)v[BA_PATTERN] ? k.c1 : k.c0;
            std::vector<Turn> p;
            const int n = fine ? 12 : 5;
            const float rv = R * tall;
            for (int j = 0; j <= n; j++) {
                float t = -PI / 2 + PI * j / n, w = cosf(t) * R * s * (1 - .16f * (1 - sinf(t)) * .5f);
                p.push_back({ sinf(t) * rv * s, w, col * lerpf(.80f, 1.12f, j / (float)n) });
            }
            m.glow = lit;
            lathe(m, c, up, p, fine ? 16 : 7);
            m.glow = false;
            vec3 knot = c - up * (rv * s);
            m.tube(knot - up * (R * .10f), knot + up * (R * .02f), R * .09f, R * .02f, fine ? 6 : 3, col * .7f);
            if (fine && !lit) m.ball(c + up * (rv * .42f) + V(-.36f, .1f, -.55f) * R * s, V(R * .15f, R * .22f, R * .12f), 7, 5, mix(col, V(1, 1, 1), .75f), 0, 1, 0);
            vec3 was = knot - up * (R * .1f); // its string hangs in a bow
            for (int j = 1; j <= (fine ? 5 : 2); j++) {
                float t = j / (float)(fine ? 5 : 2);
                vec3 now = mix(knot, V(0, 0, 0), t) + V(0, -sinf(PI * t) * R * .4f, 0) * (1 - t);
                bar(m, was, now, .004f + R * .012f, 3, V(.86f, .85f, .80f));
                was = now;
            }
        }
    } else if (kind == FL_KITE) {
        const float h = 2 * R * tall, w = R;
        vec3 o = V(0, rope * .72f + h, -rope * .62f), up = norm(V(0, .82f, .57f)), n = norm(V(0, -.57f, .82f)); // it leans back into the wind
        vec3 top = o + up * (h * .34f), low = o - up * (h * .66f), l = o - V(w, 0, 0) - n * (w * .16f), rr = o + V(w, 0, 0) - n * (w * .16f), mid = o + n * (w * .10f);
        const int pat = (int)v[BA_PATTERN];
        for (int two = 0; two < 2; two++) {
            float e = two ? .006f * R : 0;
            vec3 d = n * -e, sgn = n * (two ? -1.0f : 1.0f);
            m.tri(top + d, mid + d, l + d, k.c0, sgn);
            m.tri(top + d, mid + d, rr + d, pat ? k.c1 : k.c0, sgn);
            m.tri(low + d, mid + d, l + d, pat ? k.c1 : k.c0, sgn);
            m.tri(low + d, mid + d, rr + d, pat == PA_CHECKS || !pat ? k.c0 : pat == PA_RAINBOW ? rainbow(.5f) : k.c0, sgn);
        }
        bar(m, top, low, .012f * R, 4, ROPE);
        bar(m, l, mid, .012f * R, 4, ROPE);
        bar(m, rr, mid, .012f * R, 4, ROPE);
        vec3 was = low;
        for (int i = 0; i < many; i++) { // a tail with bows
            float t = (i + 1) * R * .42f;
            vec3 now = low + V(sinf(i * .7f + q.seed) * R * .22f * sqrtf(i + 1.0f) * .7f, -t * .62f, t * .62f + cosf(i * .5f) * R * .1f);
            bar(m, was, now, .006f * R, 3, ROPE);
            for (int two = 0; two < 2; two++) {
                vec3 s = V((two ? 1.0f : -1.0f) * R * .15f, 0, 0), c = pat == PA_RAINBOW ? rainbow(i / 7.0f) : i & 1 ? k.c1 : k.c0;
                m.tri(now, now + s + V(0, R * .08f, 0), now + s - V(0, R * .08f, 0), c, V(0, 0, 1));
            }
            was = now;
        }
        if (rope > .1f) {
            was = mid;
            for (int j = 1; j <= 14; j++) {
                float t = j / 14.0f;
                vec3 now = mix(mid, V(0, 0, 0), t) - UP * (sinf(PI * t) * rope * .07f);
                bar(m, was, now, .004f, 3, V(.88f, .87f, .82f));
                was = now;
            }
        }
    } else if (kind == FL_CHUTE) {
        const float y0 = tmax(rope, R * 1.2f) + 1.1f, rv = R * tall;
        for (int i = 0; i <= rows / 2; i++) {
            float a = PI * .5f * i / (rows / 2);
            line.push_back(V(R * cosf(a) + (i == 0 ? -R * .04f : 0), rv * sinf(a), i / (rows * .5f)));
        }
        line.insert(line.begin(), V(R * .93f, -rv * .16f, 0));
        line.back().x = 0;
        cloth(m, fine, k, V(0, y0, 0), UP, line, V(wind * R * .4f, 0, 0));
        for (int i = 0; i < (fine ? k.gores : 6); i++) bar(m, round_(2 * PI * i / (fine ? k.gores : 6)) * (R * .93f) + UP * (y0 - rv * .16f), V(i & 1 ? .16f : -.16f, 1.55f, 0), .006f + R * .0008f, 3, V(.85f, .84f, .78f));
        if ((int)v[BA_PEOPLE] > 0) {
            person(m, fine, V(0, 0, 0), 1.75f, r);
            brick(m, V(0, 1.12f, .17f), V(.15f, 0, 0), V(0, .24f, 0), V(0, 0, .09f), V(.24f, .27f, .20f));
        } else {
            brick(m, V(0, .5f, 0), V(.55f, 0, 0), V(0, .5f, 0), V(0, 0, .45f), wick);
            for (int two = 0; two < 2; two++) brick(m, V(0, .5f, 0), two ? V(.06f, 0, 0) : V(.565f, 0, 0), V(0, .51f, 0), two ? V(0, 0, .465f) : V(0, 0, .06f), wick * .6f);
            for (int i = 0; i < 4; i++) bar(m, V(i & 1 ? .5f : -.5f, 1, i & 2 ? .4f : -.4f), V(0, 1.55f, 0), .012f, 3, ROPE);
        }
    } else if (kind == FL_LANTERN) {
        const float H = 2 * R * tall;
        for (int i = 0; i <= rows / 2; i++) {
            float t = i / (rows * .5f), a = t < .72f ? lerpf(.66f, 1, smooth(0, 1, t / .72f)) : cosf(PI * .5f * powf((t - .72f) / .28f, 1.6f));
            line.push_back(V(R * a, H * t, t));
        }
        line.back().x = 0;
        cloth(m, fine, k, V(0, R * .1f, 0), UP, line);
        for (int two = 0; two < 2; two++) bar(m, round_(two * PI / 2) * (R * .66f) + UP * (R * .1f), round_(two * PI / 2 + PI) * (R * .66f) + UP * (R * .1f), R * .02f, 3, ROPE);
        m.glow = lit;
        m.tube(V(0, R * .06f, 0), V(0, R * .5f, 0), R * .12f, 0, fine ? 8 : 5, lit ? V(1, .85f, .45f) : V(.75f, .70f, .6f), false);
        m.glow = false;
        m.tube(V(0, 0, 0), V(0, R * .12f, 0), R * .12f, R * .12f, fine ? 8 : 5, STEEL * .7f);
    } else { // the saucer
        const float h = R * tall;
        const vec3 a = k.c0, b = k.c1;
        const int n = fine ? 36 : 12;
        const float y = h * .55f + rope;
        lathe(m, V(0, y, 0), UP, { { -h * .50f, 0, b * .55f }, { -h * .50f, R * .24f, b * .7f }, { -h * .40f, R * .32f, a * .80f }, { -h * .12f, R * .86f, a * .9f }, { 0, R, b }, { h * .06f, R * .97f, a }, { h * .20f, R * .62f, a * 1.04f }, { h * .34f, R * .40f, b } , { h * .36f, R * .36f, b } }, n);
        lathe(m, V(0, y, 0), UP, { { h * .36f, R * .36f, GLASS * 1.2f }, { h * .58f, R * .32f, GLASS * 1.6f }, { h * .74f, R * .20f, GLASS * 2.0f }, { h * .80f, 0, GLASS } }, fine ? 20 : 8);
        for (int i = 0; i < tmax(4, tmin(many, 40)); i++) {
            float t = 2 * PI * i / tmax(4, tmin(many, 40));
            m.glow = lit;
            m.ball(V(0, y - h * .07f, 0) + round_(t) * (R * .93f), V(R * .035f, R * .035f, R * .035f), fine ? 8 : 5, fine ? 6 : 3, lit ? i & 1 ? V(1, .85f, .45f) : V(.5f, 1, .8f) : V(.6f, .6f, .55f), 0, 1, 0);
        }
        if (lit) lathe(m, V(0, y - h * .505f, 0), UP, { { 0, 0, V(.8f, 1, .85f) }, { 0, R * .20f, V(.8f, 1, .85f) } }, fine ? 20 : 8);
        m.glow = false;
        if (rope < .05f)
            for (int i = 0; i < 3; i++) bar(m, round_(i * 2 * PI / 3) * (R * .45f) + UP * (y - h * .32f), round_(i * 2 * PI / 3) * (R * .62f), R * .018f, 6, STEEL);
    }
    float lo = 1e9f;
    for (const Vtx& t : m.v) lo = tmin(lo, t.p[1]);
    for (Vtx& t : m.v) t.p[1] -= lo;
    fitted(m);
    out.v.insert(out.v.end(), m.v.begin(), m.v.end());
}

// ---- birds
static const char* const FLOCKS[] = { "V", "line", "loose", "circle" };
enum { BI_MANY, BI_SPAN, BI_AS, BI_APART, BI_MESSY, BI_TALL, BI_FLAP, BI_OWN, BI_NECK, BI_TAIL, BI_WIDE };
static const Knob BIRDS[] = {
    { "how many", 1, 120, 1, "flock", 0 },
    { "wing span, m", .1f, 12, .01f, 0, 0 },
    { "they fly in a", 0, 3, 1, 0, FLOCKS },
    { "apart, in wing spans", 1, 12, .1f, 0, 0 },
    { "disorder", 0, 1, .01f, 0, 0 },
    { "spread up and down, m", 0, 60, .1f, 0, 0 },
    { "wings up or down", -1, 1, .01f, "bird", 0 },
    { "each its own beat", 0, 1, .01f, 0, 0 },
    { "neck", 0, 1, .01f, 0, 0 },
    { "tail", 0, 1, .01f, 0, 0 },
    { "wide wings", .5f, 2, .01f, 0, 0 },
};
static void bird(const Made& q, Mold& m, bool fine, vec3 at, float yaw, float flap, float roll) {
    const float* v = q.v;
    const float W = v[BI_SPAN], b = W * .30f, neck = W * .30f * v[BI_NECK], tail = W * lerpf(.10f, .30f, v[BI_TAIL]), ch = W * .15f * v[BI_WIDE];
    vec3 F = dirFrom(yaw, 0), R = norm(cross(F, UP)), U = UP;
    R = R * cosf(roll) + UP * sinf(roll);
    U = cross(R, F);
    auto P = [&](float s, float u, float h) { return at + F * s + R * u + U * h; };
    const vec3 body = q.c[0], tip = q.c[1], beak = q.c[2];
    const int n = fine ? 7 : 4;
    m.tube(P(b * .5f, 0, 0), P(-b * .1f, 0, 0), b * .13f, b * .20f, n, body, false);
    m.tube(P(-b * .1f, 0, 0), P(-b * .62f, 0, b * .02f), b * .20f, b * .05f, n, body * .95f, false);
    m.tube(P(b * .5f, 0, 0), P(b * .62f + neck, 0, b * .06f), b * .13f, b * .075f, n, body, true);
    m.ball(P(b * .68f + neck, 0, b * .08f), V(b * .11f, b * .105f, b * .11f), n, fine ? 5 : 3, tip * .5f + body * .5f, 0, 1, .1f);
    m.tube(P(b * .74f + neck, 0, b * .07f), P(b * .98f + neck, 0, b * .03f), b * .045f, 0, fine ? 5 : 3, beak, false);
    for (int two = 0; two < 2; two++) {
        float g = two ? 1.0f : -1.0f, a1 = flap * .75f, a2 = a1 - .35f - flap * .35f; // the hand lags behind the arm
        vec3 d1 = R * (g * cosf(a1)) + U * sinf(a1), d2 = R * (g * cosf(a2)) + U * sinf(a2), s = P(b * .18f, g * b * .1f, b * .08f), e = s + d1 * (W * .20f) + F * (W * .035f), t = e + d2 * (W * .28f) - F * (W * .06f);
        vec3 back = -F, n1 = cross(d1, F) * g, n2 = cross(d2, F) * g;
        for (int k = 0; k < 2; k++) { // both sides of it
            vec3 o1 = n1 * (k ? 1.0f : -1.0f), o2 = n2 * (k ? 1.0f : -1.0f), l = U * (k ? 0 : -W * .004f), c = k ? body : body * .85f + V(.06f, .06f, .06f);
            m.quad(s + l, e + l, e + back * ch + l, s + back * (ch * 1.25f) + l, c, o1);
            if (!fine) {
                m.tri(e + l, t + l, e + back * ch + l, mix(c, tip, .6f), o2);
                continue;
            }
            vec3 h1 = mix(e, t, .45f), h2 = mix(e, t, .8f);
            m.quad(e + l, h1 + l, h1 + back * (ch * .92f) + l, e + back * ch + l, c, o2);
            m.quad(h1 + l, h2 + l, h2 + back * (ch * .62f) + l, h1 + back * (ch * .92f) + l, mix(c, tip, .6f), o2);
            m.tri(h2 + l, t + back * (ch * .18f) + l, h2 + back * (ch * .62f) + l, tip, o2);
        }
    }
    vec3 a = P(-b * .5f, 0, b * .03f), c = P(-b * .5f - tail, -tail * .42f, b * .05f), d = P(-b * .5f - tail, tail * .42f, b * .05f);
    m.tri(a, c, d, mix(body, tip, .35f), U);
    m.tri(a - U * (W * .004f), c - U * (W * .004f), d - U * (W * .004f), body * .8f, -U);
}
static float flock(const Made& q, Mold& m, bool fine) { // tells how far down it was moved to stand on 0
    const float* v = q.v;
    const int n = (int)v[BI_MANY], as = (int)v[BI_AS];
    const size_t first = m.v.size();
    const float W = v[BI_SPAN], gap = tmin(W * v[BI_APART], 1300.0f / n), mess = v[BI_MESSY], low = W * .55f + v[BI_TALL] * .5f;
    Rng r(q.seed);
    const float loose = gap * powf((float)n, 1 / 2.0f) * .75f;
    std::vector<vec3> all;
    for (int i = 0; i < n; i++) {
        vec3 p = V(0, 0, 0);
        float yaw = 0, roll = 0;
        if (as == 0) { // one arm of the V is always a bit longer
            int k = (i + 1) / 2;
            float g = i & 1 ? 1.0f : -1.0f;
            p = V(g * k * gap * .72f, 0, k * gap * .85f - n * gap * .2f);
        } else if (as == 1) p = V((i - (n - 1) * .5f) * gap, 0, (i - (n - 1) * .5f) * gap * .25f);
        else if (as == 2) {
            for (int t = 0; t < 12; t++) {
                vec3 d = r.dir() * powf(r(), .4f);
                p = V(d.x * loose, 0, d.z * loose * 1.3f);
                bool ok = true; // not on top of another one
                for (vec3 o : all) ok = ok && len(V(o.x - p.x, 0, o.z - p.z)) > gap * .7f;
                if (ok) break;
            }
            all.push_back(p);
        } else {
            float a = i * 2 * PI / n + r(-.5f, .5f) * mess * 2 / n, R = tmax(gap * n / (2 * PI), gap) * (1 + r(-.45f, .45f) * mess);
            p = V(cosf(a) * R, 0, sinf(a) * R);
            yaw = atan2f(-sinf(a), -cosf(a)); // round and round, leaning inward
            vec3 along = V(-sinf(a), 0, cosf(a));
            yaw = yawOf(along);
            roll = .32f;
        }
        p += V(r(-1, 1), 0, r(-1, 1)) * (gap * .45f * mess);
        p.y = low + r(-.5f, .5f) * v[BI_TALL];
        yaw += r(-.3f, .3f) * mess;
        float beat = clampf(v[BI_FLAP] + r(-1, 1) * v[BI_OWN], -1, 1);
        bird(q, m, fine && n < 60, p, yaw, beat, roll + r(-.15f, .15f) * mess);
    }
    float lo = 1e9f;
    for (size_t i = first; i < m.v.size(); i++) lo = tmin(lo, m.v[i].p[1]);
    for (size_t i = first; i < m.v.size(); i++) m.v[i].p[1] -= lo;
    return lo;
}
static void birds(const Made& q, Mold& m, bool fine) { flock(q, m, fine); }

// ---- clouds to put into a land. Balls that grow into each other; what lies inside another one is left out, so only the outside is there
enum { CL_WIDE, CL_DEEP, CL_TALL, CL_HEAPS, CL_FLAT, CL_BUMPY, CL_TOWER, CL_ANVIL, CL_TORN, CL_RAIN };
static const Knob CLOUD[] = {
    { "width, m", 1, 400, .5f, 0, 0 },
    { "depth", .2f, 2, .01f, 0, 0 },
    { "height", .05f, 2.5f, .01f, 0, 0 },
    { "heaps", 1, 60, 1, "shape", 0 },
    { "flat below", 0, 1, .01f, 0, 0 },
    { "bumps", 0, 1, .01f, 0, 0 },
    { "towering in the middle", 0, 1, .01f, 0, 0 },
    { "spreads out on top", 0, 1, .01f, 0, 0 },
    { "drawn out", 0, 1, .01f, 0, 0 },
    { "rain under it", 0, 1, .01f, 0, 0 },
};
static vec3 times(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static vec3 over(vec3 a, vec3 b) { return V(a.x / b.x, a.y / b.y, a.z / b.z); }
static void cloudHeap(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    Rng r(q.seed);
    const float W = v[CL_WIDE] * .5f, dp = v[CL_DEEP], H = 2 * W * v[CL_TALL], flat = v[CL_FLAT], tower = v[CL_TOWER];
    const int n = (int)v[CL_HEAPS];
    struct Ball {
        vec3 c, s;
    };
    std::vector<Ball> all;
    // a few domes of different heights next to each other, and every dome a heap of balls: wide at the foot, narrower on the way up
    const int peaks = tmax(1, tmin(6, 1 + n / 6)), count = tmax(2, tmin(56, n + peaks * 3 + (int)(tower * 16)));
    struct Dome {
        float x, z, w, h;
    } dome[6];
    for (int j = 0; j < peaks; j++) {
        float a = j * GOLD + r(-.3f, .3f), d = j ? W * lerpf(.56f, .30f, tower) * r(.8f, 1.1f) : 0;
        dome[j] = { cosf(a) * d, sinf(a) * d * dp, W * (peaks == 1 ? 1 : j ? r(.44f, .56f) : lerpf(.66f, .92f, tower)), H * (j ? r(.42f, .78f) : 1) };
    }
    const float f = lerpf(.62f, .42f, smooth(2, 12, count / (float)peaks));
    for (int i = 0; i < count; i++) {
        const Dome& o = dome[i < count / 3 ? 0 : i % peaks]; // the tallest gets the most
        const float t = powf((i * .618034f) - floorf(i * .618034f), 1.15f), a = i * GOLD + r(-.4f, .4f);
        const float R = o.w * lerpf(sqrtf(tmax(0.0f, 1 - .86f * t * t)), .80f - .16f * t + .5f * v[CL_ANVIL] * smooth(.72f, 1, t), tower), b = R * f * r(.82f, 1.2f), d = (R - b) * sqrtf(r(.35f, 1));
        const vec3 s = V(b * (1 + v[CL_TORN] * 1.6f), tmin(b * .92f, H * .5f), b * lerpf(1, .75f, v[CL_TORN]) * lerpf(1, tmin(dp, 1.0f), .5f));
        const float low = s.y * lerpf(.8f, .1f, flat);
        all.push_back({ V(o.x + cosf(a) * d, low + t * tmax(o.h - low - s.y * .9f, 0.0f), o.z + sinf(a) * d * dp), s });
    }
    if (fine) { // smaller heads growing out of the big ones
        Rng o(q.seed, 77);
        const size_t big = all.size();
        for (size_t i = 0; i < big * 4 && all.size() < 88; i++) {
            const Ball b = all[i % big];
            float a = o(0, 6.28f), e = o(.05f, 1.35f), k = o(.34f, .56f);
            vec3 d = V(cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e));
            all.push_back({ b.c + times(d, b.s) * .74f, b.s * k });
        }
    }
    if (v[CL_ANVIL] > .02f) {
        int k = 12;
        for (int i = 0; i < k; i++) {
            float a = i * GOLD, d = sqrtf((i + .3f) / k) * W * lerpf(.4f, 1.15f, v[CL_ANVIL]);
            all.push_back({ V(cosf(a) * d + W * .15f * v[CL_ANVIL], H * .92f + r(-.03f, .03f) * H, sinf(a) * d * dp), V(W * .40f, H * .08f +W * .06f * (1 - d / (W * 1.3f)), W * .32f) * r(.8f, 1.15f) });
        }
    }
    const float cut = 0;
    float most = 0;
    for (const Ball& b : all) most = tmax(most, b.c.y + b.s.y);
    const int level = fine ? all.size() > 22 ? 2 : 3 : 1;
    const float bump = v[CL_BUMPY] * .42f;
    auto at = [&](const Ball& b, vec3 d) {
        vec3 w = b.c + times(d, b.s), u = w * (2.4f / tmax(W * .35f, .01f)) + V(80, 80, 80);
        float k = 1 + bump * (noise(u, q.seed + 1) - .5f + (fine ? .55f * (noise(u * 2.3f, q.seed + 2) - .5f) + .3f * (noise(u * 5.1f, q.seed + 3) - .5f) : 0));
        vec3 p = b.c + times(d, b.s) * k;
        p.y = p.y < cut ? lerpf(p.y, cut + (p.y - cut) * .06f, flat) : p.y;
        return p;
    };
    const std::vector<vec3>& ico = icoBall(level);
    for (const Ball& b : all)
        for (size_t i = 0; i + 2 < ico.size(); i += 3) {
            vec3 p[3] = { at(b, ico[i]), at(b, ico[i + 1]), at(b, ico[i + 2])}, c = (p[0] + p[1] + p[2]) * (1 / 3.0f);
            bool in = false;
            for (const Ball& o : all) {
                if (&o == &b) continue;
                vec3 e = over(c - o.c, o.s);
                if (dot(e, e) < .72f) {
                    in = true;
                    break;
                }
            }
            if (in) continue;
            size_t first = m.v.size();
            m.tri(p[0], p[1], p[2], q.c[0], c - b.c);
            for (size_t j = first; j < m.v.size(); j++) { // round all over, and shaded softly
                Vtx& t = m.v[j];
                vec3 w = V(t.p[0], t.p[1], t.p[2]), e = over(w - b.c, times(b.s, b.s)), whole = over(w - V(0, H * .35f, 0), V(W * W, H * H * .4f, W * W * dp * dp)), nn = norm(norm(e) * .62f + norm(whole) * .55f + V(t.n[0], t.n[1], t.n[2]) * (.10f / 127)); // partly as one big shape
                float h = clampf(w.y / tmax(most, .01f), 0, 1);
                vec3 col = mix(q.c[1], q.c[0], smooth(-.35f, .75f, nn.y * .8f + h * .7f - .2f));
                if (nn.y < 0) col = mix(col, q.c[2], smooth(0, .8f, -nn.y) * smooth(.5f, .05f, h));
                t.n[0] = (int8_t)(nn.x * 127), t.n[1] = (int8_t)(nn.y * 127), t.n[2] = (int8_t)(nn.z * 127);
                t.c[0] = (u8)(clampf(col.x, 0, 1) * 255), t.c[1] = (u8)(clampf(col.y, 0, 1) * 255), t.c[2] = (u8)(clampf(col.z, 0, 1) * 255);
            }
        }
    if (v[CL_RAIN] > .01f) { // threads of rain, slanting
        int k = (int)(v[CL_RAIN] * (fine ? 300 : 70));
        m.glow = true;
        for (int i = 0; i < k; i++) {
            float a = r(0, 6.28f), d = sqrtf(r()) * .72f, l = W * r(.5f, 1.1f), st = r(0, .35f);
            vec3 p = V(cosf(a) * d * W, 0, sinf(a) * d * W * dp), to = V(l * .22f, -l, 0);
            bar(m, p + to * st, p + to, W * .0024f, 3, V(.80f, .88f, .97f));
        }
        m.glow = false;
    }
    float lo = 1e9f;
    for (const Vtx& t : m.v) lo = tmin(lo, t.p[1]);
    for (Vtx& t : m.v) t.p[1] -= lo;
    fitted(m);
}
