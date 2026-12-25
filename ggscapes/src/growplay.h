// growplay.h - what people do for fun: ski, put sculptures into a park, and paint walls that are not theirs. Included by growdeep.h after
// growwonder.h, inside its namespace. Made in meters, looking toward -z. The lifts themselves are lines like the power lines (growwire.h),
// so that they go up any slope. Graffiti is real letters: strokes, widened, with an outline, a shadow and a shine, one layer over the other.
#pragma once

enum { K_PISTE = 48, K_ART = 49, K_SPRAY = 50 }; // their places among the kinds

// ---- letters: strokes over a grid 4 wide and 6 high, two digits a point
static const char* const STROKES[26] = { "002640 1232", "00063645443303 3342413000", "4536160501103041", "00062644422000", "46060040 0333", "460600 0333", "45361605011030414323", "0600 4640 0343", "2620 1636 1030", "4641301001", "0600 460340", "060040", "0006234640",
                                         "00064046", "160501103041453616", "00063645443303", "160501103041453616 2240", "00063645443303 2340", "453616050413334241301001", "0646 2620", "060110304146", "062046", "0610233046", "0640 4600", "062346 2320", "06460040" };
static const char* const WORDS[] = { "ox", "yo", "wax", "hex", "fuzz", "volt", "moth", "slug", "zonk", "loop", "murk", "dusk", "node", "jinx", "opal", "acid", "byte", "echo", "flux", "crank", "sweat", "scape", "razor", "datum", "quake", "goochi", "sketch", "vandal", "rocket", "tornado", "velcro", "hangtown", "midnight", "sweatshop" };
static const char* wordOf(int n, u32 sd) { // one that is about so long
    const int N = sizeof WORDS / sizeof WORDS[0];
    const char* best = WORDS[0];
    int off = 99;
    for (int i = 0; i < N; i++) {
        const char* w = WORDS[(i + (sd * 2654435761u >> 16)) % N];
        const int d = abs((int)strlen(w) - n);
        if (d < off) off = d, best = w;
    }
    return best;
}
struct P2 {
    float x, y;
};
static P2 operator+(P2 a, P2 b) { return { a.x + b.x, a.y + b.y }; }
static P2 operator-(P2 a, P2 b) { return { a.x - b.x, a.y - b.y }; }
static P2 operator*(P2 a, float k) { return { a.x * k, a.y * k }; }
static float len2(P2 a) { return sqrtf(a.x * a.x + a.y * a.y); }
typedef std::vector<P2> Trace;
typedef Fun<vec3(P2)> Tint;
static std::vector<Trace> letter(char c, bool round) { // its middle at 0, its foot at 0, one high
    std::vector<Trace> o(1);
    if (c < 'a' || c > 'z') return o;
    for (const char* s = STROKES[c - 'a']; *s;) {
        if (*s == ' ') { o.push_back(Trace()), s++; continue; }
        o.back().push_back({ (s[0] - '2') * .18f, (s[1] - '0') / 6.0f }), s += 2;
    }
    if (round)
        for (Trace& t : o) { // cut the corners once
            if (t.size() < 3) continue;
            Trace q = { t[0] };
            for (size_t i = 1; i + 1 < t.size(); i++) q.push_back(t[i] + (t[i - 1] - t[i]) * .28f), q.push_back(t[i] + (t[i + 1] - t[i]) * .28f);
            q.push_back(t.back());
            t = q;
        }
    return o;
}
struct Can { // paint on a wall: o is where the wall starts, X goes to the right for whoever looks at it
    Yard& y;
    vec3 o, X, out;
    float e, b; // how thick a layer is, and how many are under it already
    vec3 at(P2 p, float k) const { return o + X * p.x + UP * p.y + out * (e * (b + k + 1)); }
    void tri(P2 a, P2 c, P2 d, float k, const Tint& C) {
        if (fabsf((c.x - a.x) * (d.y - a.y) - (c.y - a.y) * (d.x - a.x)) < 1e-7f) return;
        const vec3 p[3] = { at(a, k), at(c, k), at(d, k) }, n[3] = { out, out, out }, q[3] = { C(a), C(c), C(d) };
        soft(y.m, p, n, q);
    }
    void quad(P2 a, P2 c, P2 d, P2 f, float k, const Tint& C) { tri(a, c, d, k, C), tri(a, d, f, k, C); }
    void poly(const Trace& p, float k, const Tint& C) { // round its middle
        P2 m = { 0, 0 };
        for (P2 q : p) m = m + q * (1.0f / p.size());
        for (size_t i = 0; i < p.size(); i++) tri(m, p[i], p[(i + 1) % p.size()], k, C);
    }
    void disc(P2 c, float rx, float ry, float k, const Tint& C, int n = 18) {
        Trace p;
        n = y.n(n, tmax(6, n / 2));
        for (int i = 0; i < n; i++) p.push_back({ c.x + rx * cosf(2 * PI * i / n), c.y + ry * sinf(2 * PI * i / n) });
        poly(p, k, C);
    }
    void stroke(const Trace& l0, float r, float k, const Tint& C, bool round) {
        Trace l;
        for (P2 p : l0) if (l.empty() || len2(p - l.back()) > 1e-4f) l.push_back(p);
        if (l.size() < 2) return;
        P2 was = { 0, 0 };
        for (size_t i = 0; i + 1 < l.size(); i++) {
            const P2 d = (l[i + 1] - l[i]) * (1 / len2(l[i + 1] - l[i])), s = { -d.y * r, d.x * r };
            const P2 a = round ? l[i] : l[i] - d * (r * .8f), c = round ? l[i + 1] : l[i + 1] + d * (r * .8f);
            quad(a + s, c + s, c - s, a - s, k, C);
            if (round && i) { // the gap on the outside of a bend
                const float g = was.x * s.y - was.y * s.x > 0 ? -1.0f : 1.0f;
                const P2 u = was * g, v = s * g;
                P2 m = u + v;
                const float L = len2(m);
                if (L > r * .1f && y.fine) m = m * (r / L), tri(l[i], l[i] + u, l[i] + m, k, C), tri(l[i], l[i] + m, l[i] + v, k, C);
                else tri(l[i], l[i] + u, l[i] + v, k, C);
            }
            for (int e_ = 0; e_ < 2 && round; e_++) { // round ends
                if (e_ ? i + 2 < l.size() : i > 0) continue;
                const P2 c0 = e_ ? l[i + 1] : l[i], f = d * (e_ ? r : -r);
                const int n = y.n(6, 2);
                for (int j = 0; j < n; j++) {
                    const float a0 = PI * j / n, a1 = PI * (j + 1) / n;
                    tri(c0, c0 + s * cosf(a0) + f * sinf(a0), c0 + s * cosf(a1) + f * sinf(a1), k, C);
                }
            }
            was = s;
        }
    }
};
static vec3 can_(u32 sd, int i) { // a color somebody would have a can of
    static const vec3 CANS[] = { { .93f, .16f, .30f }, { .98f, .50f, .10f }, { .99f, .82f, .14f }, { .30f, .78f, .28f }, { .10f, .72f, .70f }, { .14f, .46f, .92f }, { .48f, .26f, .84f }, { .96f, .36f, .70f }, { .92f, .92f, .90f }, { .55f, .86f, .96f } };
    return CANS[(int)(spot(i, 3, 91, sd) * 9.999f)];
}
// A name in letters as thick as they get. at: the middle of its foot
static void piece(Can& c, const char* w, P2 at, float W, float H, float wild, vec3 F1, vec3 F2, vec3 line, vec3 halo, u32 sd, float drip) {
    const int n = (int)strlen(w);
    const bool round = wild < .5f, fine = c.y.fine;
    auto S = [&](int i, int j) { return spot(i, j, 92, sd); };
    const float r = round ? .185f : .115f, ol = .05f, edge = r + .16f, pitch = round ? .82f : .84f, tails = round ? 0 : 1.0f;
    const float all = (n - 1) * pitch + .72f + 2 * edge + tails, s = tmin(H / (1.08f + 2 * edge), W / all), st = clampf(W / (all * s), 1, 1.45f);
    std::vector<std::vector<Trace>> L(n);
    for (int i = 0; i < n; i++) {
        L[i] = letter(w[i], round);
        if (!round && i == n - 1) L[i].push_back({ { .36f, .02f }, { .70f, -.04f }, { .84f, .46f } }), L[i].push_back({ { .64f, .28f }, { .85f, .52f }, { .98f, .22f } }); // an arrow
        if (!round && !i) L[i].push_back({ { -.36f, .98f }, { -.66f, 1.02f }, { -.80f, .66f } });
        const float a = (S(i, 1) - .5f) * (round ? .24f : .30f), ca = cosf(a), sa = sinf(a), tall = 1 + (S(i, 2) - .5f) * (round ? .10f : .16f), up = (S(i, 3) - .5f) * .08f;
        for (Trace& t : L[i])
            for (P2& q : t) {
                const float qy = (q.y - .5f) * tall, qx = q.x * st + (round ? 0 : .20f * qy);
                q = at + P2{ (qx * ca - qy * sa + (i - (n - 1) * .5f) * pitch * st) * s, (qx * sa + qy * ca + .54f + up + edge) * s };
            }
    }
    auto flat = [](vec3 q) { return [q](P2) { return q; }; };
    if (fine) for (auto& l : L) for (Trace& t : l) c.stroke(t, (r + .145f) * s, 0, flat(halo), round);
    for (int k = fine ? 1 : 2; k < 3; k++) // it stands out from the wall
        for (auto& l : L) for (Trace t : l) { for (P2& q : t) q = q + P2{ .042f * k * s, -.05f * k * s }; c.stroke(t, (r + ol) * s, 1, flat(line * .8f), round); }
    for (int i = 0; i < n; i++) {
        const float hue_ = S(i, 5) - .5f;
        for (Trace& t : L[i]) c.stroke(t, (r + ol) * s, 2 + i * 2.0f, flat(line), round);
        for (Trace& t : L[i]) c.stroke(t, r * s, 3 + i * 2.0f, [&](P2 p) { return mix(F2, F1, smooth(.15f, .85f, (p.y - at.y) / H + .16f * sinf(p.x * 5 / H + i))) * (1 + .12f * hue_); }, round);
        if (!fine) continue;
        for (size_t j = 0; j < L[i].size(); j++) { // where the light falls on it
            const Trace& t = L[i][j];
            if (t.size() < 2 || (j && S(i, 9 + (int)j) < .4f)) continue;
            const P2 a = t[0], b = t[1], o = P2{ -r * .42f * s, r * .38f * s };
            c.stroke({ a + (b - a) * .10f + o, a + (b - a) * .58f + o }, r * .13f * s, 4 + n * 2.0f, flat(V(1, 1, .98f)), true);
            c.disc(a + (b - a) * .76f + o, r * .12f * s, r * .12f * s, 4 + n * 2.0f, flat(V(1, 1, .98f)), 8);
        }
    }
    for (int i = 0; i < (int)(drip * n * 1.6f) && fine; i++) {
        const Trace& t = L[i % n][0];
        const P2 a = S(i, 20) < .5f ? t[0] : t.back();
        const float l = tmin((.25f + .7f * S(i, 21)) * s * drip, a.y - .03f);
        if (l > .02f * s) c.stroke({ a, a - P2{ 0, l } }, .016f * s, 1.5f, flat(S(i, 22) < .5f ? line * .8f : F2), true), c.disc(a - P2{ 0, l }, .024f * s, .03f * s, 1.5f, flat(S(i, 22) < .5f ? line * .8f : F2), 8);
    }
}
static void tagged(Can& c, const char* w, P2 at, float H, vec3 col, u32 sd) { // written in one go, with a wide pen
    const int n = (int)strlen(w);
    auto S = [&](int i, int j) { return spot(i, j, 93, sd); };
    auto C = [&](P2) { return col; };
    const float a = (S(0, 1) - .35f) * .3f, ca = cosf(a), sa = sinf(a), r = H * (.045f + .03f * S(0, 2)), lean = .12f + .4f * S(0, 3);
    auto T = [&](float x, float h) { const float q = x + lean * (h - .5f); return at + P2{ (q * ca - h * sa) * H, (q * sa + h * ca) * H }; };
    for (int i = 0; i < n; i++)
        for (Trace t : letter(w[i], c.y.fine)) {
            const float tall = .75f + .55f * S(i, 4);
            for (P2& q : t) q = T(q.x * .95f + (i - (n - 1) * .5f) * .74f, q.y * tall);
            c.stroke(t, r, 0, C, c.y.fine);
        }
    if (!c.y.fine) return;
    const float w_ = n * .37f;
    if (S(1, 5) < .6f) c.stroke({ T(-w_, -.12f), T(-w_ * .3f, -.20f), T(w_ * .4f, -.10f), T(w_ * 1.15f, -.24f), T(w_ * .9f, -.30f) }, r * .8f, 0, C, true);
    if (S(1, 6) < .4f) c.stroke({ T(-.3f, 1.22f), T(-.36f, 1.55f), T(-.14f, 1.36f), T(0, 1.62f), T(.14f, 1.36f), T(.36f, 1.55f), T(.3f, 1.22f), T(-.3f, 1.22f) }, r * .7f, 0, C, true); // a crown
    else if (S(1, 7) < .5f) for (int k = 0; k < 3; k++) { const float g = k * PI / 3 + .3f; c.stroke({ T(w_ + .25f - .14f * cosf(g), .8f - .14f * sinf(g)), T(w_ + .25f + .14f * cosf(g), .8f + .14f * sinf(g)) }, r * .7f, 0, C, true); }
}
static void picture(Can c, float W, float H, int which, u32 sd, vec3 A, vec3 B, vec3 C) { // a mural from edge to edge
    auto S = [&](int i, int j) { return spot(i, j, 94, sd); };
    auto flat = [](vec3 q) { return [q](P2) { return q; }; };
    const float X = W * .5f, m = tmin(W, H);
    auto strip = [&](float k, const Fun<float(float)>& lo, const Fun<float(float)>& hi, const Tint& T) { // between two lines from side to side
        const int n = c.y.n(26, 9);
        for (int i = 0; i < n; i++) {
            const float a = -X + W * i / n, b = -X + W * (i + 1) / n;
            auto h = [&](float v) { return clampf(v, 0, H); };
            c.quad({ a, h(lo(a)) }, { b, h(lo(b)) }, { b, h(hi(b)) }, { a, h(hi(a)) }, k, T);
        }
    };
    which = (which - 1) % 5;
    if (which == 0) { // hills, and a sun with rays
        const P2 s = { (S(0, 0) - .5f) * W * .4f, H * .62f };
        strip(0, [&](float) { return 0.0f; }, [&](float) { return H; }, flat(mix(C, V(1, .95f, .85f), .55f)));
        for (int i = 0; i < 16; i++) {
            const float a0 = 2 * PI * i / 16, a1 = 2 * PI * (i + .5f) / 16;
            auto rim = [&](float a) { const float cx = cosf(a), sy = sinf(a), tx = cx > 0 ? (X - s.x) / tmax(cx, 1e-4f) : (X + s.x) / tmax(-cx, 1e-4f), ty = sy > 0 ? (H - s.y) / tmax(sy, 1e-4f) : s.y / tmax(-sy, 1e-4f); return s + P2{ cx, sy } * tmin(tx, ty); };
            c.tri(s, rim(a0), rim(a1), 1, flat(mix(C, V(1, .9f, .6f), .2f)));
        }
        c.disc(s, m * .20f, m * .20f, 2, flat(V(.99f, .86f, .40f)), 34), c.disc(s, m * .155f, m * .155f, 3, flat(mix(A, V(1, .8f, .3f), .3f)), 34);
        for (int k = 0; k < 6; k++) { const float base = H * (.46f - k * .085f), f = 2 + k * .6f, ph = S(k, 3) * 6; strip(4.0f + k, [&](float) { return 0.0f; }, [&](float x) { return base + H * .055f * sinf(x / W * f * 3 + ph) + H * .02f * sinf(x / W * 17 + ph); }, flat(mix(k & 1 ? A : B, k & 1 ? C : A, k * .13f) * (1 - .06f * k))); }
    } else if (which == 1) { // it looks back
        strip(0, [&](float) { return 0.0f; }, [&](float) { return H; }, flat(B));
        for (int i = 0; i < 9; i++) c.disc({ (S(i, 1) - .5f) * W * .8f, H * (.1f + .8f * S(i, 2)) }, m * .07f, m * .07f, 1, flat(i & 1 ? A : C), 20);
        const float w = tmin(X * .84f, H * .8f), h = tmin(w * .60f, H * .34f), cy = H * .47f;
        auto lid = [&](float g, float grow_) { Trace t; for (int i = 0; i <= 20; i++) { const float x = lerpf(-1, 1, i / 20.0f); t.push_back({ x * w * grow_, cy + g * h * grow_ * powf(1 - x * x, .8f) }); } return t; };
        for (int k = 0; k < 2; k++) { Trace t = lid(1, k ? 1 : 1.14f), l = lid(-1, k ? 1 : 1.14f); for (int i = 19; i > 0; i--) t.push_back(l[i]); c.poly(t, 2.0f + k, flat(k ? V(.97f, .96f, .92f) : V(.07f, .06f, .08f))); }
        c.disc({ 0, cy }, h * .80f, h * .80f, 4, flat(V(.07f, .06f, .08f)), 40), c.disc({ 0, cy }, h * .72f, h * .72f, 5, flat(A), 40);
        for (int i = 0; i < 22; i++) { const float a = 2 * PI * i / 22; c.tri({ cosf(a) * h * .30f, cy + sinf(a) * h * .30f }, { cosf(a - .10f) * h * .69f, cy + sinf(a - .10f) * h * .69f }, { cosf(a + .10f) * h * .69f, cy + sinf(a + .10f) * h * .69f }, 6, flat(C)); }
        c.disc({ 0, cy }, h * .36f, h * .36f, 7, flat(V(.05f, .05f, .06f)), 30), c.disc({ -h * .24f, cy + h * .28f }, h * .14f, h * .14f, 8, flat(V(1, 1, 1)), 18), c.disc({ h * .20f, cy - h * .22f }, h * .06f, h * .06f, 8, flat(V(1, 1, 1)), 12);
        for (int i = 0; i < 9; i++) { const float x = lerpf(-.8f, .8f, i / 8.0f); const P2 a = { x * w * 1.12f, cy + 1.10f * h * powf(1 - x * x, .8f) }; c.stroke({ a, a + P2{ x * h * .34f, h * .30f } }, h * .035f, 3, flat(V(.07f, .06f, .08f)), true); }
    } else if (which == 2) { // flowers as tall as a house
        strip(0, [&](float) { return 0.0f; }, [&](float) { return H; }, [&](P2 p) { return mix(B, C, p.y / H); });
        const int n = tmax(2, (int)(W / m * 3));
        for (int i = 0; i < n; i++) {
            const float x = -X + W * (i + .5f) / n + (S(i, 2) - .5f) * W * .1f / n, h = H * (.42f + .36f * S(i, 1)), R = tmin(m * .19f, tmin(X - fabsf(x), H - h)) * .98f;
            const vec3 P = i % 3 == 0 ? A : i % 3 == 1 ? V(.97f, .93f, .84f) : mix(A, V(1, .8f, .2f), .6f), G = V(.12f, .34f, .20f);
            c.stroke({ { x, 0 }, { x + R * .3f, h * .4f }, { x, h } }, m * .014f, 1 + i * 5.0f, flat(G), true);
            for (int g = -1; g <= 1; g += 2) c.poly({ { x + R * .2f, h * .3f }, { x + g * R * .55f, h * .44f }, { x + g * R * .92f, h * .60f }, { x + g * R * .25f, h * .50f } }, 2 + i * 5.0f, flat(G * 1.35f));
            for (int k = 0; k < 9; k++) { const float a = 2 * PI * k / 9 + i; const P2 d = { cosf(a), sinf(a) }, s = { -d.y, d.x }, o = { x, h }; c.poly({ o + d * (R * .15f), o + d * (R * .55f) + s * (R * .24f), o + d * (R * .92f) + s * (R * .13f), o + d * R, o + d * (R * .92f) - s * (R * .13f), o + d * (R * .55f) - s * (R * .24f) }, 3 + i * 5.0f, flat(P * (k & 1 ? .88f : 1))); }
            c.disc({ x, h }, R * .30f, R * .30f, 4 + i * 5.0f, flat(V(.34f, .18f, .10f)), 20), c.disc({ x, h }, R * .20f, R * .20f, 5 + i * 5.0f, flat(V(.92f, .66f, .16f)), 16);
        }
    } else if (which == 3) { // nothing but shapes
        const int nx = tmax(2, (int)(W / m * 4 + .5f)), ny = tmax(2, (int)(H / m * 4 + .5f));
        const float w = W / nx, h = H / ny;
        const vec3 five[5] = { A, B, C, V(.96f, .93f, .86f), V(.12f, .12f, .16f) };
        for (int j = 0; j < ny; j++)
            for (int i = 0; i < nx; i++) {
                const float x = -X + i * w, v = j * h;
                const int a = (int)(S(i, j + 5) * 4.99f), b = (a + 1 + (int)(S(i, j + 35) * 3.99f)) % 5, t = (int)(S(i, j + 65) * 4.99f);
                c.quad({ x, v }, { x + w, v }, { x + w, v + h }, { x, v + h }, 0, flat(five[a]));
                const float g = S(i, j + 95);
                if (t < 2) { // a quarter of a circle
                    const P2 o = { x + (g < .5f ? 0 : w), v + (t ? 0 : h) };
                    for (int k = 0; k < c.y.n(10, 4); k++) { const float a0 = PI * .5f * k / c.y.n(10, 4), a1 = PI * .5f * (k + 1) / c.y.n(10, 4), sx = g < .5f ? w : -w, sy = t ? h : -h; c.tri(o, o + P2{ sx * cosf(a0), sy * sinf(a0) }, o + P2{ sx * cosf(a1), sy * sinf(a1) }, 1, flat(five[b])); }
                } else if (t == 2) g < .5f ? c.tri({ x, v }, { x + w, v }, { x + w, v + h }, 1, flat(five[b])) : c.tri({ x, v }, { x + w, v }, { x, v + h }, 1, flat(five[b]));
                else if (t == 3) c.disc({ x + w * .5f, v + h * .5f }, w * .36f, h * .36f, 1, flat(five[b]), 24), c.disc({ x + w * .5f, v + h * .5f }, w * .17f, h * .17f, 2, flat(five[(b + 2) % 5]), 18);
                else for (int k = 0; k < 3; k++) c.quad({ x, v + h * (k + .15f) / 3 }, { x + w, v + h * (k + .15f) / 3 }, { x + w, v + h * (k + .65f) / 3 }, { x, v + h * (k + .65f) / 3 }, 1, flat(five[b]));
            }
    } else { // a fish out of water
        strip(0, [&](float) { return 0.0f; }, [&](float) { return H; }, [&](P2 p) { return mix(B * .7f, B, p.y / H); });
        for (int k = 0; k < 5; k++) { const float base = H * (.08f + .2f * k), ph = k * 1.7f + 6 * S(k, 1); strip(1, [&](float x) { return base + H * .02f * sinf(x / m * 9 + ph); }, [&](float x) { return base + H * .035f + H * .02f * sinf(x / m * 9 + ph); }, flat(mix(B, V(1, 1, 1), .28f))); }
        const float L = tmin(X * .90f, H * .75f), cy = H * .52f;
        auto half = [&](float t) { return L * .36f * powf(tmax(0.0f, sinf(PI * clampf(t, 0.0f, 1.0f))), .7f) * (1 - .45f * t); }; // t from the nose to the tail
        auto bend = [&](float t) { return cy + L * .10f * sinf(t * 4.2f); };
        auto at = [&](float t, float s) { return P2{ -L * .85f + 1.45f * L * t, bend(t) + s * half(t) }; };
        for (int g = -1; g <= 1; g += 2) c.poly({ at(.84f, 0), { L * .74f, bend(1) + g * L * .26f }, { L * .97f, bend(1) + g * L * .38f }, { L * .82f, bend(1) } }, 2, flat(A * .9f)), c.poly({ at(.30f, g * .8f), { -L * .02f, cy + g * L * .42f }, { L * .20f, cy + g * L * .47f }, at(.62f, g * .8f) }, 2, flat(A * .82f));
        const int n = c.y.n(22, 9);
        for (int k = 0; k < 2; k++) for (int i = 0; i < n; i++) { const float a = i / (float)n, b = (i + 1.0f) / n, q = k ? 1 : 1.12f; c.quad(at(a, -q), at(b, -q), at(b, q), at(a, q), 3.0f + k, k ? Tint([&](P2 p) { return mix(V(.98f, .95f, .88f), A, smooth(-.4f, .5f, (p.y - cy) / (L * .3f))); }) : Tint([](P2) { return V(.07f, .07f, .09f); })); }
        for (int i = 1; i < 7; i++) for (int j = -2; j <= 2; j++) { const P2 o = at(.24f + i * .095f + (j & 1) * .045f, j * .36f); const float R = half(.24f + i * .095f) * .20f; Trace t; for (int a = 0; a <= 6; a++) t.push_back(o + P2{ R * sinf(PI * a / 6.0f), R * cosf(PI * a / 6.0f) }); c.stroke(t, L * .009f, 5, flat(mix(A, C, .5f) * .8f), false); }
        c.disc(at(.11f, .22f), L * .055f, L * .055f, 6, flat(V(1, 1, 1)), 18), c.disc(at(.105f, .22f), L * .030f, L * .030f, 7, flat(V(.05f, .05f, .06f)), 14);
    }
}
// A wall somebody has found. o: the middle of its foot. Old names get rolled over, big pieces go over that, and quick ones fill the gaps.
static void sprayOver(Yard& y, vec3 o, vec3 X, vec3 out, float W, float H, float much, u32 sd) {
    auto S = [&](int i, int j) { return spot(i, j, 95, sd); };
    Can c = { y, o, X, out, .0022f, 0 };
    const vec3 INK = V(.06f, .055f, .07f);
    const int blocks = tmax(1, (int)(W / 4));
    for (int i = 0; i < blocks; i++) { // someone keeps painting it gray again
        if (S(i, 1) > much * .85f) continue;
        const float x0 = -W * .5f + W * (i + .08f * S(i, 2)) / blocks, x1 = -W * .5f + W * (i + .94f) / blocks, h0 = H * .04f + H * .1f * S(i, 3), h1 = H * (.66f + .3f * S(i, 4));
        const vec3 col = S(i, 5) < .6f ? V(.60f, .59f, .56f) * (.8f + .4f * S(i, 6)) : mix(can_(sd, i + 40), V(.7f, .7f, .7f), .45f);
        const int n = y.n(7, 2);
        for (int k = 0; k < n; k++) c.quad({ lerpf(x0, x1, k / (float)n), h0 + H * .02f * S(k, i + 9) }, { lerpf(x0, x1, (k + 1.0f) / n), h0 + H * .02f * S(k + 1, i + 9) }, { lerpf(x0, x1, (k + 1.0f) / n), h1 + H * .05f * S(k + 1, i + 19) }, { lerpf(x0, x1, k / (float)n), h1 + H * .05f * S(k, i + 19) }, 0, [&](P2) { return col; });
    }
    float x = -W * .5f + H * .05f;
    int no = 0;
    for (; x < W * .5f - H * .8f && no < 7; no++) {
        const float w = tmin(H * (1.5f + 1.3f * S(no, 30)), W * .5f - x), wild = S(no, 31);
        if (S(no, 32) < .25f + much * .75f && w > H * .7f) {
            const int n = tmax(2, tmin(7, (int)(w / H * 2.2f)));
            const vec3 F = can_(sd, no * 3), G = can_(sd, no * 3 + 1), Q = can_(sd, no * 3 + 2);
            const float h = H * (.62f + .30f * S(no, 33));
            c.b = 1.0f + (no & 1) * 20;
            piece(c, wordOf(n, sd + no * 13), { x + w * .5f, H * .06f }, w * .97f, h, wild, F, mix(G, F, .15f), S(no, 34) < .75f ? INK : V(.94f, .94f, .92f), S(no, 34) < .75f ? mix(Q, V(1, 1, 1), .35f) : INK * 2, sd + no * 31, S(no, 35) * .8f);
        }
        x += w + H * .06f;
    }
    const int tags = (int)(W * tmin(H, 3.0f) * much * .27f + .5f);
    for (int i = 0; i < tags; i++) {
        const float h = .22f + .34f * S(i, 41);
        if (!y.fine && i % 3) continue;
        const char* w = wordOf(3 + (int)(S(i, 42) * 3.9f), sd + i * 5);
        const float half = strlen(w) * .42f * h;
        if (half * 2 > W * .9f || h * 1.8f > H) continue;
        c.b = 42.0f + i % 6;
        tagged(c, w, { (S(i, 43) - .5f) * (W - 2 * half - h * .6f), .12f * H + (H - h * 1.7f - .12f * H) * S(i, 44) }, h, S(i, 45) < .5f ? INK : S(i, 45) < .68f ? V(.84f, .86f, .88f) : can_(sd, i + 60), sd + i * 17);
    }
}

// ---- graffiti
static const char* const SPRAYS[] = { "big piece", "bubble letters", "tags", "mural", "painted wall", "underpass", "painted house", "painted train", "skate park", "spray cans" };
enum { SY_PIECE, SY_BUBBLE, SY_TAGS, SY_MURAL, SY_WALL, SY_UNDER, SY_HOUSE, SY_TRAIN, SY_SKATE, SY_CANS, SY_N };
enum { SY_WHAT, SY_SIZE, SY_LETTERS, SY_WILD, SY_MUCH, SY_DRIP, SY_WORN, SY_LIT };
static const Knob SPRAY[] = {
    { "what", 0, SY_N - 1, 1, 0, SPRAYS },
    { "size, m", .2f, 80, .1f, 0, 0 },
    { "letters, or which picture", 1, 10, 1, 0, 0 },
    { "wild", 0, 1, .01f, 0, 0 },
    { "how much paint", 0, 1, .01f, 0, 0 },
    { "drips", 0, 1, .01f, 0, 0 },
    { "worn", 0, 1, .01f, "looks", 0 },
    { "lights", 0, 1, 1, 0, NOYES },
};
static void sprayed(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SY_WHAT], n = (int)v[SY_LETTERS];
    const float much = v[SY_MUCH], worn = v[SY_WORN];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 151);
    Yard y = { m, r, fine, v[SY_LIT] > .5f, 1, q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, RIGHT = -EX, DUST = V(.40f, .36f, .30f); // for whoever stands in front of it
    if (what == SY_PIECE || what == SY_BUBBLE) {
        Can c = { y, V(0, 0, 0), RIGHT, -EZ, .0022f, 0 };
        const float H = 2, W = H * (what == SY_BUBBLE ? .62f : .72f) * (n + .8f);
        piece(c, wordOf(n, sd), { 0, 0 }, W, H, what == SY_BUBBLE ? 0 : v[SY_WILD], A, mix(A, C, what == SY_BUBBLE ? .25f : 1), B, mix(C, V(1, 1, 1), .5f), sd, v[SY_DRIP]);
    } else if (what == SY_TAGS) {
        Can c = { y, V(0, 0, 0), RIGHT, -EZ, .0022f, 0 };
        for (int i = 0; i < n; i++) { c.b = (float)i; tagged(c, wordOf(3 + (int)(r() * 3.5f), sd + i * 3), { (i % 3 - 1) * 1.5f + r(-.3f, .3f), .15f + (i / 3) * .85f + r(-.1f, .1f) }, r(.35f, .62f), i % 3 == 0 ? A : i % 3 == 1 ? B : C, sd + i * 7); }
    } else if (what == SY_MURAL) {
        picture({ y, V(0, 0, 0), RIGHT, -EZ, .004f, 0 }, 8, 5, n, sd, A, B, C);
    } else if (what == SY_WALL) { // it was put there to keep people out
        const float W = 14, H = 3;
        const int k = y.n(7, 3);
        for (int i = 0; i < k; i++) slab(y, lerpf(-W, W, i / (float)k) * .5f + .015f, lerpf(-W, W, (i + 1.0f) / k) * .5f - .015f, 0, H - .02f * (i % 3), -.14f, .14f, C * r(.92f, 1.04f));
        slab(y, -W * .5f - .05f, W * .5f + .05f, H, H + .12f, -.2f, .2f, C * .86f), slab(y, -W * .5f - .1f, W * .5f + .1f, -.05f, .12f, -.32f, .32f, C * .7f);
        wear(m, worn, sd, DUST);
        for (int g = -1; g <= 1; g += 2) sprayOver(y, V(0, .14f, g * .141f), EX * (float)g, EZ * (float)g, W, H - .16f, g < 0 ? much : much * .7f, sd + (g > 0 ? 500 : 0));
    } else if (what == SY_UNDER) { // where it stays dry, and nobody looks. One goes through along z
        const float w = 6, L = 11, H = 4.8f;
        slab(y, -w - 1, w + 1, -.12f, .02f, -L - 1, L + 1, C * .52f);
        for (int g = -1; g <= 1; g += 2) {
            slab(y, g * (w - .7f), g * w, .02f, .18f, -L, L, C * .82f), slab(y, g * w, g * (w + 1.0f), 0, H, -L, L, C * .95f); // the walls
            for (int e = -1; e <= 1; e += 2) { // and wings, that hold back the bank
                const vec3 a = V(g * (w + .5f), 0, e * L), b = V(g * (w + 6), 0, e * (L + 3.4f)), up0 = UP * (H + 1.3f), up1 = UP * 1.4f, o = norm(V(g * -.35f, 0, (float)e)), t = o * -.5f;
                m.quad(a, b, b + up1, a + up0, C * .92f, o), m.quad(a + t, b + t, b + up1 + t, a + up0 + t, C * .8f, -o), m.quad(a + up0, b + up1, b + up1 + t, a + up0 + t, C * 1.05f, UP), m.quad(b, b + t, b + up1 + t, b + up1, C * .86f, V((float)g, 0, 0));
            }
        }
        slab(y, -w - 1.2f, w + 1.2f, H, H + 1.1f, -L, L, C * .88f);
        for (int k = 0; k < y.n(6, 3); k++) { const float x = lerpf(-w + .8f, w - .8f, k / (y.n(6, 3) - 1.0f)); slab(y, x - .25f, x + .25f, H - .55f, H, -L, L, C * .7f); }
        slab(y, -w - 6, w + 6, H + 1.1f, H + 1.2f, -L + .5f, L - .5f, V(.20f, .20f, .21f)); // the road over it
        for (int g = -1; g <= 1; g += 2) {
            slab(y, -w - 6, w + 6, H + 1.0f, H + 2.1f, g * (L - .4f), g * L, C), slab(y, -w - 6, w + 6, H + .7f, H + 1.0f, g * (L - .2f), g * L, C * .8f);
            guard(y, { V(-w - 6, H + 2.1f, g * (L - .2f)), V(-w * .5f, H + 2.1f, g * (L - .2f)), V(w * .5f, H + 2.1f, g * (L - .2f)), V(w + 6, H + 2.1f, g * (L - .2f)) }, .5f, STEEL);
            for (int k = 0; k < 3; k++) { m.glow = y.lit; slab(y, g * (w - .06f), g * (w - .22f), H - .55f, H - .40f, -7 + k * 7 - .8f, -7 + k * 7 + .8f, y.lit ? V(1, .82f, .55f) : V(.6f, .6f, .56f)); m.glow = false; }
        }
        wear(m, worn, sd, DUST);
        for (int g = -1; g <= 1; g += 2) {
            sprayOver(y, V(g * (w - .001f), .2f, 0), EZ * (float)-g, EX * (float)-g, 2 * L - .4f, 3.5f, much, sd + (g > 0 ? 300 : 0));
            if (fine) { Can c = { y, V(0, H + 1.05f, g * (L + .002f)), EX * (float)g, EZ * (float)g, .0022f, 0 }; piece(c, wordOf(n, sd + g * 9), { r(-3, 3), 0 }, 7, 1, .2f + .8f * (g > 0), V(.92f, .92f, .92f), V(.70f, .74f, .80f), V(.06f, .06f, .07f), A, sd + g, .3f); } // how did they get up there
        }
    } else if (what == SY_HOUSE) { // the house next door was torn down, and left it a blank side
        const float w = 6, H = 17, D = 7;
        slab(y, -w, w, 0, H, -D, D, C), slab(y, -w - .15f, w + .15f, H, H + .9f, -D - .15f, D + .15f, C * .84f), slab(y, -w - .06f, w + .06f, 0, .9f, -D - .06f, D + .06f, C * .62f);
        for (int g = -1; g <= 1; g += 2) {
            panes(y, V(g * w, 1.5f, -D + .6f), EZ * (2 * D - 1.2f), UP * (H - 2.2f), EX * (float)g, 6, 5, V(.18f, .24f, .28f), .4f);
            for (int f = 1; f < 5 && fine; f++) slab(y, g * w, g * (w + .12f), .7f + f * 3.05f, .95f + f * 3.05f, -D, D, C * .8f);
        }
        panes(y, V(-w + .5f, 1.5f, D), EX * (2 * w - 1), UP * (H - 2.2f), EZ, 5, 5, V(.18f, .24f, .28f), .4f);
        for (int k = 0; k < 3; k++) slab(y, -4 + k * 3.4f, -3.2f + k * 3.4f, H + .5f, H + 2.3f, 1 + k * .6f, 2.4f + k * .6f, V(.50f, .30f, .22f) * r(.85f, 1.1f));
        if (fine) for (int k = 0; k < 2; k++) bar(m, V(w - .35f - k * 11.3f, 0, -D - .09f), V(w - .35f - k * 11.3f, H, -D - .09f), .07f, 6, STEEL * .7f);
        wear(m, worn, sd, DUST);
        picture({ y, V(0, 1.6f, -D - .002f), RIGHT, -EZ, .005f, 0 }, 2 * w - 1.6f, H - 2.4f, n, sd, A, B, mix(A, V(.98f, .86f, .5f), .7f));
        if (much > .3f) sprayOver(y, V(0, .1f, -D - .062f), RIGHT, -EZ, 2 * w - 1, 1.5f, much * .8f, sd + 77);
    } else if (what == SY_TRAIN) { // from one end to the other, in one night
        const float L = 9.4f, w = 1.45f, y0 = 1.05f, y1 = 3.55f;
        net(m, y.n(14, 6), 1, false, UP, [&](float u, float t) { const float a = PI * u; return V(lerpf(-L, L, t), y1 + .42f * powf(tmax(0.0f, sinf(a)), .7f), -cosf(a) * w); }, [&](float, float, vec3, vec3) { return C * .72f; });
        slab(y, -L, L, y0, y1, -w, w, C), slab(y, -L + .1f, L - .1f, .75f, y0, -w + .2f, w - .2f, INKY * 1.6f);
        for (int g = -1; g <= 1; g += 2) {
            Trace e;
            for (int i = 0; i <= 10; i++) e.push_back({ -cosf(PI * i / 10) * w, y1 + .42f * powf(tmax(0.0f, sinf(PI * i / 10)), .7f) });
            Can c = { y, V(g * L, 0, 0), EZ * (float)-g, EX * (float)g, 0, 0 };
            c.poly(e, 0, [&](P2) { return C * .9f; });
            slab(y, g * L, g * (L + .05f), y0 + .1f, y0 + 2.1f, -.42f, .42f, C * .6f), slab(y, g * (L + .05f), g * (L + .06f), y0 + 1.1f, y0 + 1.9f, -.28f, .28f, INKY);
            slab(y, g * L, g * (L + .6f), .82f, 1.0f, -.12f, .12f, INKY * 2);
            for (int k = 0; k < 2; k++) { // wheels, two and two
                const float x = g * (L - 2.6f) + (k ? 1.05f : -1.05f);
                for (int s = -1; s <= 1; s += 2) turned(m, V(x, .46f, s * .72f), EZ * (float)s, { { 0, 0, STEEL * .5f }, { 0, .46f, STEEL * .6f }, { .13f, .46f, STEEL * .55f }, { .13f, .34f, STEEL * .4f }, { .10f, 0, STEEL * .4f } }, y.n(18, 7));
            }
            slab(y, g * (L - 2.6f) - 1.5f, g * (L - 2.6f) + 1.5f, .42f, .74f, -.98f, -.86f, INKY * 1.5f), slab(y, g * (L - 2.6f) - 1.5f, g * (L - 2.6f) + 1.5f, .42f, .74f, .86f, .98f, INKY * 1.5f);
        }
        if (fine) for (int k = 0; k < 3; k++) slab(y, -5.4f + k * 4.4f, -3.4f + k * 4.4f, y1 + .36f, y1 + .62f, -.6f, .6f, C * .6f);
        for (int s = -1; s <= 1; s += 2)
            for (int k = 0; k < 7; k++) { // windows, and three doors
                const float x = -7.7f + k * 2.57f;
                const bool door = k % 3 == 0;
                const vec3 pane_ = y.lit ? V(.96f, .86f, .62f) : V(.13f, .17f, .20f);
                if (door) { slab(y, x - .78f, x + .78f, y0 + .02f, y0 + 2.12f, s * w, s * (w + .012f), C * .78f); slab(y, x - .012f, x + .012f, y0 + .02f, y0 + 2.12f, s * w, s * (w + .02f), INKY); }
                for (int d = 0; d < (door ? 2 : 1); d++) { const float x0 = door ? x + (d ? .12f : -.64f) : x - .95f, x1 = door ? x0 + .52f : x + .95f; m.glow = y.lit; slab(y, x0, x1, y0 + 1.05f, y0 + 1.92f, s * w, s * (w + .018f), pane_); m.glow = false; }
            }
        wear(m, worn, sd, DUST);
        for (int s = -1; s <= 1; s += 2) sprayOver(y, V(0, y0 + .03f, s * (w + .021f)), EX * (float)s, EZ * (float)s, 2 * L - .3f, y1 - y0 - .1f, much, sd + (s > 0 ? 900 : 0));
    } else if (what == SY_SKATE) {
        const float X = 15, Z = 9, h = 2.2f, R = 2.6f;
        slab(y, -X, X, -.25f, 0, -Z, Z, C * .92f);
        const float reach = acosf(1 - h / R), run = R * sinf(reach);
        for (int g = -1; g <= 1; g += 2) { // up at both ends
            const float x0 = g * (X - 1.6f - run);
            auto up = [&](float t) { const float a = reach * t; return V(x0 + g * R * sinf(a), .004f + R * (1 - cosf(a)), 0); };
            net(m, 1, y.n(14, 6), false, UP - EX * (float)g, [&](float u, float t) { return up(t) + EZ * lerpf(-Z + 1, Z - 1, u); }, [&](float, float t, vec3 p, vec3) { return C * (.98f + .06f * bumpy(p, .8f, sd)); });
            slab(y, g * (X - 1.6f), g * X, h - .16f, h, -Z + 1, Z - 1, C), slab(y, g * (X - .25f), g * X, 0, h - .16f, -Z + 1, Z - 1, C * .9f);
            bar(m, V(g * (X - 1.6f), h + .02f, -Z + 1), V(g * (X - 1.6f), h + .02f, Z - 1), .045f, y.n(7, 3), STEEL * 1.2f);
            for (int s = -1; s <= 1; s += 2) { // its flanks
                const int k = y.n(12, 5);
                for (int i = 0; i < k; i++) { const vec3 a = up(i / (float)k), b = up((i + 1.0f) / k), o = EZ * (s * (Z - 1)); m.quad(o + V(a.x, 0, 0), o + V(b.x, 0, 0), o + b, o + a, C * .84f, EZ * (float)s); }
                slab(y, g * (X - 1.6f), g * X, 0, h - .16f, s * (Z - 1), s * (Z - 1.2f), C * .84f);
            }
            guard(y, { V(g * (X - .1f), h, -Z + 1.1f), V(g * (X - .1f), h, -Z * .3f), V(g * (X - .1f), h, Z * .3f), V(g * (X - .1f), h, Z - 1.1f) }, 1.05f, STEEL);
        }
        const float b = 1.0f; // a box to go over, with a ledge and a rail
        for (int g = -1; g <= 1; g += 2) {
            m.quad(V(g * 1.4f, b, -2.4f), V(g * 1.4f, b, 2.4f), V(g * 4.6f, .003f, 2.4f), V(g * 4.6f, .003f, -2.4f), C * 1.02f, V(g * .3f, 1, 0));
            for (int s = -1; s <= 1; s += 2) m.tri(V(g * 1.4f, 0, s * 2.4f), V(g * 4.6f, 0, s * 2.4f), V(g * 1.4f, b, s * 2.4f), C * .84f, EZ * (float)s);
        }
        slab(y, -1.4f, 1.4f, 0, b, -2.4f, 2.4f, C), slab(y, -1.4f, 1.4f, b, b + .42f, .9f, 1.6f, C * .8f);
        bar(m, V(-4.4f, .62f, -5.2f), V(4.4f, .62f, -5.2f), .05f, y.n(8, 3), A); // a rail to slide on
        for (int k = 0; k < 4; k++) bar(m, V(-4.2f + k * 2.8f, 0, -5.2f), V(-4.2f + k * 2.8f, .62f, -5.2f), .035f, y.n(6, 3), STEEL);
        for (int k = 0; k < 3; k++) slab(y, -4 , 4, k * .17f, (k + 1) * .17f, 5.2f + k * .4f, 6.8f, C * (.9f + .05f * k)); // three steps
        slab(y, -9, 9, 0, 3, Z - .3f, Z, C * .95f);
        for (int g = -1; g <= 1; g += 2) bar(m, V(g * 9.6f, 0, Z - .5f), V(g * 9.6f, 8, Z - .5f), .11f, y.n(8, 4), STEEL * .8f), glim(y, V(g * 9.6f, 8.1f, Z - .9f), .32f, V(1, .92f, .72f));
        wear(m, worn, sd, DUST);
        sprayOver(y, V(0, .05f, Z - .302f), RIGHT, -EZ, 17.6f, 2.85f, much, sd);
        if (fine) sprayOver(y, V(0, .05f, Z + .002f), EX, EZ, 17.6f, 2.85f, much * .7f, sd + 70); // and toward the street
        for (int g = -1; g <= 1; g += 2) sprayOver(y, V(g * (X + .002f), .05f, 0), EZ * (float)-g * -1.0f, EX * (float)g, 2 * Z - 2.4f, 1.9f, much * .8f, sd + 40 + g);
        if (fine) { Can c = { y, V(0, .05f, -2.402f), RIGHT, -EZ, .0022f, 0 }; piece(c, wordOf(4, sd + 3), { 0, 0 }, 2.7f, .9f, 0, A, B, V(.06f, .06f, .07f), V(1, 1, 1), sd, .3f); }
    } else { // what they left behind
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = i ? .07f * sqrtf((float)i) + .03f : 0, h = .185f, R = .033f;
            const bool lies = i > 2 && i % 4 == 3;
            const vec3 col = i % 3 == 0 ? A : i % 3 == 1 ? B : C, p = V(cosf(a) * e, lies ? R : 0, sinf(a) * e), d = lies ? round_(a * 2.3f) : UP;
            turned(m, p, d, { { 0, 0, STEEL }, { 0, R * .95f, STEEL }, { .006f, R, STEEL * 1.2f }, { .012f, R, col }, { h * .50f, R, WHITISH }, { h * .56f, R, col }, { h * .82f, R, STEEL * 1.2f }, { h * .92f, R * .55f, STEEL * 1.3f }, { h * .94f, R * .50f, i % 5 == 1 ? WHITISH : col }, { h * 1.10f, R * .48f, i % 5 == 1 ? WHITISH : col }, { h * 1.13f, 0, col } }, y.n(20, 8));
        }
    }
    landed(m, out, v[SY_SIZE], sd);
}

// ---- sculptures
static const char* const ARTS[] = { "bent steel plates", "standing mobile", "stacked boulders", "ring", "mirror bean", "balloon dog", "giant spider", "twisting stack", "balanced cubes", "pierced stone", "walking figures", "arch of chairs", "big letters", "needles", "wind vanes" };
enum { AR_PLATES, AR_MOBILE, AR_TOTEM, AR_RING, AR_BEAN, AR_DOG, AR_SPIDER, AR_STACK, AR_CUBES, AR_PIERCED, AR_WALKERS, AR_CHAIRS, AR_LETTERS, AR_NEEDLES, AR_VANES, AR_N };
enum { AR_WHAT, AR_SIZE, AR_MANY, AR_TWIST, AR_THICK, AR_PLINTH, AR_WORN, AR_LIT };
static const Knob ART[] = {
    { "what", 0, AR_N - 1, 1, 0, ARTS },
    { "size, m", .3f, 60, .1f, 0, 0 },
    { "how many", 1, 40, 1, 0, 0 },
    { "twisted", 0, 1, .01f, 0, 0 },
    { "thick", .3f, 2, .01f, 0, 0 },
    { "on a plinth", 0, 1, .01f, 0, 0 },
    { "weathered", 0, 1, .01f, "looks", 0 },
    { "lights", 0, 1, 1, 0, NOYES },
};
static void artwork(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[AR_WHAT], many = (int)v[AR_MANY];
    const float twist = v[AR_TWIST], T = v[AR_THICK];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 157);
    Yard y = { m, r, fine, v[AR_LIT] > .5f, 1, q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C;
    auto S = [&](int i, int j) { return spot(i, j, 96, sd); };
    auto gloss = [&](vec3 col) { return [col](float, float, vec3, vec3 n) { return mix(col * (.62f + .38f * (n.y * .5f + .5f)), V(1, 1, 1), .75f * smooth(.90f, .985f, dot(n, norm(V(-.35f, .8f, -.5f))))); }; }; // lacquer
    if (what == AR_PLATES) { // tons of it, and it only leans
        const int n = tmin(many, 6);
        for (int i = 0; i < n; i++) {
            const float R = 5 + i * 1.7f, H = 3.6f, th = .06f * T, a0 = i * PI * twist + .5f, span = 1.9f - i * .10f;
            auto at = [&](float u, float t, float k) { const float a = a0 + (u - .5f) * 2 * span, lean = (i & 1 ? 1 : -1) * .14f * sinf(a * 1.3f + i); return round_(a) * (R + k + H * t * lean) + UP * (H * t); };
            const int nu = y.n(38, 12), nv = y.n(9, 2);
            auto rust = [&](float, float t, vec3 p, vec3) { return mix(mix(A, B, patch(V(p.x, p.y * .35f, p.z), 1.1f, sd + i)), C, .7f * patch(V(p.x * 2.5f, p.y * .3f, p.z * 2.5f), 1.7f, sd + 9, 2.4f) * smooth(.1f, 1, t)); };
            const vec3 mid = round_(a0);
            net(m, nu, nv, false, mid, [&](float u, float t) { return at(u, t, th); }, rust), net(m, nu, nv, false, -mid, [&](float u, float t) { return at(u, t, -th); }, rust);
            net(m, nu, 1, false, UP, [&](float u, float t) { return at(u, 1, lerpf(-th, th, t)); }, rust);
            for (int e = 0; e < 2; e++) net(m, 1, 1, false, at((float)e, 0, 0) - at(.5f, 0, 0), [&](float u, float t) { return at((float)e, t, lerpf(-th, th, u)); }, rust);
        }
    } else if (what == AR_MOBILE) { // the wind sets it going
        for (int i = 0; i < 3; i++) { const float a = i * 2 * PI / 3 + .5f; hose(m, { round_(a) * 1.7f, round_(a) * .9f + UP * .7f, round_(a) * .28f + UP * 2.2f, UP * 4.6f }, { .10f * T, .12f * T, .10f * T, .04f * T }, y.n(8, 4), C); }
        vec3 p = UP * 4.6f;
        float yaw = .3f, L = 2.6f;
        auto leaf = [&](vec3 o, float R, vec3 col, float tilt) { // hangs by a wire
            bar(m, o, o - UP * (R * .45f), .012f, 3, C);
            const vec3 d = norm(V(sinf(tilt * 7), .55f, cosf(tilt * 5))), u = norm(cross(d, UP)), w = cross(u, d), c = o - UP * (R * .5f) - w * (w.y > 0 ? R * .8f : -R * .8f);
            const int k = y.n(18, 8);
            for (int g = -1; g <= 1; g += 2) for (int i = 0; i < k; i++) { auto e = [&](int j) { const float a = 2 * PI * j / k; return c + u * (cosf(a) * R * (1 + .30f * sinf(a))) + w * (sinf(a) * R * .72f) + d * (g * .012f); }; m.tri(c + d * (g * .012f), e(i), e(i + 1), col * (g < 0 ? .86f : 1), d * (float)g); }
        };
        const int n = tmax(2, tmin(many, 11));
        for (int i = 0; i < n; i++) {
            const vec3 d = round_(yaw), a = p + d * (L * .62f) - UP * (L * .10f), b = p - d * L - UP * (L * .06f);
            hose(m, { a, p + UP * (.05f * L), b }, { .022f * T }, y.n(5, 3), C);
            leaf(a, L * .30f, i % 3 == 0 ? A : i % 3 == 1 ? B : A * .9f, S(i, 1));
            if (i == n - 1) { leaf(b, L * .26f, B, S(i, 2)); break; }
            bar(m, b, b - UP * (.20f * L), .012f, 3, C);
            p = b - UP * (.20f * L), yaw += PI + .9f + twist * 1.4f * (S(i, 3) - .3f), L *= .80f;
        }
    } else if (what == AR_TOTEM) {
        float h = 0;
        const int n = tmin(many, 9);
        for (int i = 0; i < n; i++) {
            const float R = (1 - .45f * i / n) * T * r(.85f, 1.15f), hy = R * r(.55f, .8f);
            const vec3 col = i % 5 == 0 ? A : i % 5 == 1 ? B : i % 5 == 2 ? C : i % 5 == 3 ? V(C.y, C.x, C.z) : V(A.z, A.x, A.y);
            rockAt(m, V(r(-.12f, .12f) * R, h + hy * .82f, r(-.12f, .12f) * R), V(R, hy, R * r(.8f, 1)), r(0, 6), r, y.n(24, 8), y.n(15, 5), .35f + .4f * twist, [&](vec3 p, vec3 nn) { return col * (.88f + .14f * nn.y + .10f * bumpy(p, 3, sd + i)); });
            h += hy * 1.40f;
        }
    } else if (what == AR_RING || what == AR_PIERCED) {
        const bool hole = what == AR_PIERCED;
        const int turns = (int)(twist * 8 + .5f);
        const float R = 2;
        net(m, y.n(hole ? 60 : 96, hole ? 20 : 30), y.n(hole ? 26 : 16, 8), false, BODY + EX, [&](float u, float t) {
            const float a = 2 * PI * u, g = 2 * PI * t + a * turns * .25f * !hole;
            float w = hole ? (.80f + .38f * sinf(a + 2.4f) + .14f * sinf(2 * a + 1)) * T * .8f : .30f * T;
            const vec3 d = V(sinf(a), cosf(a), 0);
            const float k = hole ? 1 : 1 / powf(powf(fabsf(cosf(2 * PI * t)), 7) + powf(fabsf(sinf(2 * PI * t)), 7), 1 / 7.0f);
            const float RR = hole ? R * (.82f + .12f * sinf(2 * a + .6f)) : R;
            return d * (RR + cosf(g) * w * k) * 1.0f + EZ * (sinf(g) * w * k * (hole ? .85f : 1)) + (hole ? EX * (.35f * cosf(a)) : V(0, 0, 0));
        }, [&](float u, float t, vec3 p, vec3 n) { return hole ? mix(A, B, patch(p, 1.1f, sd)) * (.80f + .22f * n.y) : mix(mix(A, B, .5f + .5f * n.y), V(1, 1, .96f), .7f * smooth(.86f, .97f, dot(n, norm(V(-.4f, .7f, -.6f))))); });
        // which way is out differs from side to side: look away from the middle of the tube
        for (size_t i = 0; i + 2 < m.v.size(); i += 3) {
            const vec3 p = V((m.v[i].p[0] + m.v[i + 1].p[0] + m.v[i + 2].p[0]) / 3, (m.v[i].p[1] + m.v[i + 1].p[1] + m.v[i + 2].p[1]) / 3, (m.v[i].p[2] + m.v[i + 1].p[2] + m.v[i + 2].p[2]) / 3);
            const float a = atan2f(p.x, p.y), RR = hole ? R * (.82f + .12f * sinf(2 * a + .6f)) : R;
            const vec3 c = V(sinf(a), cosf(a), 0) * RR + (hole ? EX * (.35f * cosf(a)) : V(0, 0, 0)), n = V(m.v[i].n[0], m.v[i].n[1], m.v[i].n[2]);
            if (dot(n, p - c) >= 0) continue;
            for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) m.v[i + k].n[j] = (int8_t)-m.v[i + k].n[j];
            std::swap(m.v[i + 1], m.v[i + 2]);
        }
    } else if (what == AR_BEAN) { // the whole park is in it, bent
        net(m, y.n(64, 20), y.n(40, 13), true, BODY, [&](float u, float t) {
            const float a = 2 * PI * u, h = PI * (t - .5f), x = cosf(h) * cosf(a) * 3, z = cosf(h) * sinf(a) * 1.75f * T, s = sinf(h);
            return V(x, s > 0 ? s * 1.75f + .10f * x * x * .15f : s * (.25f + 1.25f * smooth(.5f, 2.6f, fabsf(x))), z);
        }, [&](float, float, vec3 p, vec3 n) {
            const float s = clampf(n.y, -1, 1) + .05f * bumpy(p, .9f, sd);
            const vec3 sky = mix(V(.93f, .95f, .97f), A, smooth(.10f, .85f, s)), low = mix(V(.36f, .36f, .36f), B, smooth(0, .5f, -s));
            const float trees = .06f + .07f * noise(V(n.x * 9 + 20, 3, n.z * 9 + 20), sd);
            return s > trees ? mix(sky, V(1, 1, 1), smooth(.93f, .99f, dot(n, norm(V(-.35f, .8f, -.45f))))) : s > -.05f ? mix(B, C, .7f) * .55f : low;
        });
    } else if (what == AR_DOG) {
        auto balloon = [&](vec3 a, vec3 b, float R) { worm(m, { a, mix(a, b, .06f), mix(a, b, .5f), mix(a, b, .94f), b }, { R * .18f, R * .74f, R, R * .74f, R * .18f }, y.n(26, 9), y.n(18, 7), gloss(A)); };
        const float R = .36f * T;
        for (int g = -1; g <= 1; g += 2) {
            balloon(V(g * .36f, .02f, .95f), V(g * .24f, 1.36f, .82f), R), balloon(V(g * .36f, .02f, -.80f), V(g * .24f, 1.36f, -.72f), R);
            balloon(V(g * .10f, 2.52f, -1.02f), V(g * .52f, 3.46f, -.86f), R * .78f); // ears
        }
        balloon(V(0, 1.44f, .98f), V(0, 1.44f, -.86f), R * 1.12f), balloon(V(0, 1.45f, -.84f), V(0, 2.56f, -.98f), R * .95f), balloon(V(0, 2.52f, -.98f), V(0, 2.42f, -2.16f), R), balloon(V(0, 1.50f, .96f), V(0, 2.62f, 1.28f), R * .62f);
        orb(m, V(0, 2.42f, -2.20f), R * .24f, y.n(12, 5), y.n(8, 4), [&](vec3) { return A * .8f; }), orb(m, V(0, 2.68f, 1.30f), R * .17f, y.n(10, 5), y.n(7, 4), [&](vec3) { return A * .8f; });
    } else if (what == AR_SPIDER) {
        const float H = 4.4f;
        auto skin = [&](float, float, vec3 p, vec3 n) { return mix(A, B, patch(p, 2.2f, sd)) * (.72f + .30f * (n.y * .5f + .5f)); };
        worm(m, { V(0, H + .1f, -.75f), V(0, H + .25f, -.2f), V(0, H + .35f, .5f), V(0, H + .7f, 1.5f), V(0, H + .55f, 2.3f) }, { .10f * T, .42f * T, .34f * T, .82f * T, .08f * T }, y.n(24, 9), y.n(26, 9), skin);
        for (int i = 0; i < 8; i++) {
            const float g = i & 1 ? 1.0f : -1.0f, a = -1.05f + (i / 2) * .72f + r(-.08f, .08f), far_ = 3.9f + .7f * S(i, 1);
            const vec3 d = V(g * cosf(a), 0, sinf(a)), h = V(g * .3f, H + .15f, -.35f + .24f * (i / 2)), k1 = h + d * (far_ * .40f) + UP * (1.25f + .5f * S(i, 2)), k2 = h + d * (far_ * .82f) - UP * (1.0f), foot = V(h.x, 0, h.z) + d * far_;
            hose(m, { h, mix(h, k1, .5f) + UP * .22f, k1, mix(k1, k2, .5f) + d * .20f, k2, foot }, { .15f * T, .13f * T, .15f * T, .10f * T, .11f * T, .028f * T }, y.n(9, 4), mix(A, B, S(i, 3)) * .9f);
        }
        for (int i = 0; i < y.n(7, 3); i++) orb(m, V(r(-.3f, .3f), H - .05f - .1f * (i & 1), 1.1f + r(-.4f, .5f)), .13f, 9, 6, [&](vec3 d) { return C * (.8f + .2f * d.y); }); // eggs, of marble
    } else if (what == AR_STACK) {
        const int n = tmax(4, many);
        const float h = 6.0f / n;
        for (int i = 0; i < n; i++) {
            const float t = i / (float)n, a = twist * 2 * PI * t, L = (1.0f - .35f * sinf(PI * t)) * T;
            brick(m, UP * (h * (i + .5f)), V(cosf(a), 0, sinf(a)) * L, UP * (h * .43f), V(-sinf(a), 0, cosf(a)) * (L * .62f), mix(A, B, t));
        }
    } else if (what == AR_CUBES) {
        vec3 c = V(0, 0, 0);
        const int n = tmin(many, 8);
        for (int i = 0; i < n; i++) {
            const float s = (1 - .08f * i) * T * .8f, a = i * (.5f + twist) + .3f;
            const float cx = .8165f, sx = .5774f; // standing on a corner
            const vec3 X = V(cx * cosf(a), sx, cx * sinf(a)), Y = V(cx * cosf(a + 2 * PI / 3), sx, cx * sinf(a + 2 * PI / 3)), Z = V(cx * cosf(a + 4 * PI / 3), sx, cx * sinf(a + 4 * PI / 3));
            const float up = s * 1.732f;
            c += UP * (i ? up * .86f : up);
            const vec3 o = c + V(r(-.12f, .12f), 0, r(-.12f, .12f)) * s, col = i % 3 == 0 ? A : i % 3 == 1 ? B : C;
            brick(m, o, X * s, Y * s, Z * s, col);
            c += UP * (up * .86f);
        }
    } else if (what == AR_WALKERS) {
        const int n = tmin(many, 9);
        for (int i = 0; i < n; i++) {
            const vec3 o = V((i - (n - 1) * .5f) * .95f + r(-.1f, .1f), .12f, r(-.9f, .9f)), col = mix(A, B, S(i, 1));
            const float step_ = r(.30f, .48f), k = .042f * T;
            const vec3 hip = o + V(0, 1.42f, 0), chest = o + V(0, 2.12f, -.14f), nk = o + V(0, 2.42f, -.20f);
            for (int g = -1; g <= 1; g += 2) {
                const vec3 foot = o + V(g * .08f, .03f, -g * step_), knee = o + V(g * .08f, .74f, -g * step_ * .45f - .08f);
                hose(m, { foot - EZ * .20f, foot, foot + UP * .10f, knee, hip + EX * (g * .05f) }, { k * .8f, k * 1.2f, k * .85f, k, k * 1.3f }, y.n(8, 4), col);
                const vec3 sh = chest + V(g * .16f, .12f, 0), el = o + V(g * .24f, 1.72f, g * .16f), hand = o + V(g * .20f, 1.36f, g * .24f - .10f);
                hose(m, { sh, el, hand }, { k, k * .75f, k * .8f }, y.n(7, 3), col);
            }
            worm(m, { hip, mix(hip, chest, .5f), chest + UP * .10f, nk }, { k * 1.5f, k * 1.7f, k * 3.4f, k * .8f }, y.n(12, 5), y.n(12, 4), [&](float, float, vec3 p, vec3) { return col * (.85f + .3f * bumpy(p, 9, sd)); }, .62f);
            worm(m, { nk, nk + V(0, .10f, -.01f), nk + V(0, .24f, -.04f), nk + V(0, .36f, -.02f) }, { k * .8f, k * 1.5f, k * 1.9f, k * .4f }, y.n(10, 5), y.n(8, 4), col);
        }
        slab(y, -n * .5f - .4f, n * .5f + .4f, 0, .14f, -1.7f, 1.7f, B * .8f);
    } else if (what == AR_CHAIRS) { // sit down who can
        const int n = tmax(6, tmin(many, 30));
        for (int i = 0; i < n; i++) {
            const float a = PI * (i + .2f) / (n - .6f), t = a + r(-.5f, .5f) * (.4f + twist), g = r(-.8f, .8f);
            const vec3 c = V(cosf(a) * 3.2f, tmax(.42f, sinf(a) * 4.4f), r(-.1f, .1f)), U = norm(V(cosf(t), sinf(t), .25f * g)), Z = norm(cross(EZ + EX * (.4f * g), U)), X = cross(U, Z), col = i % 3 == 0 ? A : i % 3 == 1 ? B : C;
            brick(m, c, X * .25f, U * .025f, Z * .25f, col);
            for (int k = 0; k < 4; k++) { const vec3 f = c + X * (k & 1 ? .22f : -.22f) + Z * (k & 2 ? .22f : -.22f); brick(m, f - U * .22f, X * .022f, U * .22f, Z * .022f, col * .85f); if (k & 2) brick(m, f + U * .26f, X * .022f, U * .26f, Z * .022f, col * .9f); }
            for (int k = 0; k < y.n(2, 1); k++) brick(m, c + Z * .22f + U * (.28f + k * .18f), X * .22f, U * .045f, Z * .015f, col);
        }
    } else if (what == AR_LETTERS) { // one can climb on them
        const char* w = wordOf(tmin(many, 9), sd);
        const int n = (int)strlen(w);
        const float r0 = .105f * T, deep = .22f;
        for (int i = 0; i < n; i++)
            for (const Trace& t : letter(w[i], false))
                for (size_t k = 0; k + 1 < t.size(); k++) {
                    const P2 a = t[k], b = t[k + 1], d = (b - a) * (1 / tmax(1e-4f, len2(b - a)));
                    auto at = [&](P2 p) { return V(-(p.x + (i - (n - 1) * .5f) * 1.02f), p.y + r0, twist * .4f * (S(i, 1) - .5f)); };
                    const vec3 D = V(-d.x, d.y, 0), N = V(d.y, d.x, 0);
                    const vec3 col = i % 3 == 0 ? A : i % 3 == 1 ? B : C;
                    const bool shut = len2(t[0] - t.back()) < 1e-3f, first = !k && !shut, last = k + 2 == t.size() && !shut;
                    const vec3 p = at(a) - D * (first ? r0 : 0), q_ = at(b) + D * (last ? r0 : 0);
                    brick(m, (p + q_) * .5f, D * (len(q_ - p) * .5f), N * r0, EZ * (deep * (1 - .004f * k)), col);
                    if (!last) turned(m, at(b) - EZ * (deep * .997f), EZ, { { 0, 0, col }, { 0, r0, col }, { 2 * deep * .997f, r0, col }, { 2 * deep * .997f, 0, col } }, y.n(16, 6)); // round where it bends
                }
    } else if (what == AR_NEEDLES) {
        for (int i = 0; i < tmax(4, many); i++) {
            const float a = i * GOLD, e = sqrtf((i + .5f) / tmax(4, many)), L = (4.6f - 1.6f * e) * r(.85f, 1.1f);
            const vec3 f = round_(a) * (e * .7f), d = norm(UP + round_(a) * (e * (.35f + .9f * twist)));
            rod(m, f, f + d * L, .075f * T, .012f, y.n(8, 3), i % 4 == 0 ? A : i % 4 == 1 ? B : STEEL * 1.3f, true);
            if (y.lit) glim(y, f + d * L, .06f, C);
        }
    } else { // each turns at its own speed
        const int n = tmin(many, 14);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = i ? 1.1f * sqrtf((float)i) : 0, H = r(3.2f, 5.6f), t = r(0, 6.28f);
            const vec3 p = V(cosf(a) * e, 0, sinf(a) * e), top = p + UP * H, d = round_(t), s = V(-d.z, 0, d.x);
            rod(m, p, top, .05f * T, .028f * T, y.n(8, 4), C, true);
            const int k = 5 + (int)(twist * 4);
            for (int j = 0; j < k; j++) { const float g = 2 * PI * j / k; const vec3 b = s * cosf(g) + UP * sinf(g), w = s * -sinf(g) + UP * cosf(g), c = top + d * .16f; const vec3 col = j & 1 ? A : B; for (int u = -1; u <= 1; u += 2) m.quad(c + b * .08f, c + b * .55f + w * .20f + d * .12f, c + b * .95f + w * .05f, c + b * .55f - w * .10f, col * (u < 0 ? .84f : 1), d * (float)u); }
            orb(m, top + d * .17f, .085f, y.n(10, 5), y.n(7, 4), [&](vec3) { return C; }), bar(m, top, top + d * .16f, .025f, 5, C);
        }
    }
    vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
    for (const Vtx& t : m.v) lo = V(tmin(lo.x, t.p[0]), tmin(lo.y, t.p[1]), tmin(lo.z, t.p[2])), hi = V(tmax(hi.x, t.p[0]), tmax(hi.y, t.p[1]), tmax(hi.z, t.p[2]));
    if (what != AR_BEAN && what != AR_DOG) wear(m, v[AR_WORN] * .8f, sd, V(.34f, .38f, .28f));
    const float H = v[AR_PLINTH] * .3f * tmax(hi.x - lo.x, hi.y - lo.y);
    if (H > .02f) {
        for (Vtx& t : m.v) t.p[1] += H - lo.y;
        const float e = tmin(.25f, H);
        slab(y, lo.x - e, hi.x + e, 0, H, lo.z - e, hi.z + e, CONCRETE * 1.12f), slab(y, lo.x - e * 1.4f, hi.x + e * 1.4f, 0, H * .12f, lo.z - e * 1.4f, hi.z + e * 1.4f, CONCRETE * .9f);
    }
    landed(m, out, v[AR_SIZE], sd);
}

// ---- in the snow
static const char* const PISTES[] = { "lift station", "ski lodge", "snow cannon", "slalom gates", "ski jump", "skiers", "skis in the snow", "snowman", "jumps and rails", "piste map", "igloo", "orange net", "ski jumper" };
enum { PI_STATION, PI_LODGE, PI_GUN, PI_GATES, PI_JUMP, PI_SKIERS, PI_RACK, PI_SNOWMAN, PI_PARK, PI_MAP, PI_IGLOO, PI_NET, PI_JUMPER, PI_N };
enum { PI_WHAT, PI_SIZE, PI_MANY, PI_WIDE, PI_SNOW, PI_WORN, PI_LIT };
static const Knob PISTE[] = {
    { "what", 0, PI_N - 1, 1, 0, PISTES },
    { "size, m", .5f, 200, .1f, 0, 0 },
    { "how many", 1, 24, 1, 0, 0 },
    { "width", .5f, 2, .01f, 0, 0 },
    { "snow on it", 0, 1, .01f, "looks", 0 },
    { "worn", 0, 1, .01f, 0, 0 },
    { "running, lit", 0, 1, 1, 0, NOYES },
};
static void skier(Yard& y, vec3 o, float yaw, vec3 coat_, vec3 pants, bool board, float crouch) { // o: on the snow between the feet. Down the slope is ahead
    Mold one;
    one.keep = y.m.keep;
    Mold& m = one;
    const int n = y.n(10, 5);
    const vec3 SKIN = V(.80f, .60f, .48f), DARK = V(.08f, .08f, .10f), GLOVE = V(.12f, .12f, .15f);
    const float d = crouch * .22f;
    const vec3 hip = V(0, .92f - d, .16f + d * .9f), chest = V(0, 1.34f - d * 1.2f, -.04f - d * .3f), nk = V(0, 1.50f - d * 1.3f, -.12f - d * .5f), head = nk + V(0, .15f, -.05f);
    for (int g = -1; g <= 1; g += 2) {
        const vec3 foot = board ? V(0, .13f, g * .24f) : V(g * .13f, .13f, 0), knee = board ? V(-.14f, .52f - d * .4f, g * .20f) : V(g * .14f, .54f - d * .4f, -.24f - d * .4f), h = hip + (board ? EZ * (g * .07f) : EX * (g * .10f));
        if (!board) { // skis, that turn up in front
            const vec3 a = V(g * .13f, .022f, 0);
            brick(m, a - EZ * .10f, EX * .045f, UP * .012f, EZ * .78f, y.B);
            const vec3 t = a - EZ * .88f, u = V(t.x, .11f, -1.06f);
            m.quad(t - EX * .045f, t + EX * .045f, u + EX * .025f, u - EX * .025f, y.B * 1.05f, V(0, 1, .5f)), m.quad(t - EX * .045f, t + EX * .045f, u + EX * .025f, u - EX * .025f, y.B * .7f, V(0, -1, -.5f));
        }
        pillow(m, foot + V(0, .02f, board ? 0 : -.04f), EX * (board ? .15f : .065f), UP * .10f, EZ * (board ? .065f : .15f), .35f, n, y.n(6, 3), DARK);
        hose(m, { foot + UP * .08f, mix(foot, knee, .55f), knee, mix(knee, h, .5f), h }, { .075f, .085f, .085f, .105f, .12f }, n, pants);
        const vec3 sh = chest + V(g * .19f, .07f, .01f), el = sh + V(g * .15f, -.22f, board ? -.02f : -.10f), hand = board ? el + V(g * .20f, .04f, -.12f) : el + V(g * .02f, -.03f, -.27f);
        hose(m, { sh, el, hand }, { .078f, .064f, .052f }, n, coat_);
        orb(m, hand, .062f, n, y.n(7, 4), [&](vec3) { return GLOVE; });
        if (board) continue;
        const vec3 tip = V(g * .52f, .22f, .52f), dd = norm(tip - hand), top = hand - dd * .10f; // the pole goes right through the fist
        rod(m, top, tip, .012f, .009f, y.n(6, 3), V(.72f, .74f, .78f), true), turned(m, tip - dd * .07f, dd, { { 0, 0, DARK }, { 0, .045f, DARK }, { .012f, .045f, DARK }, { .012f, 0, DARK } }, y.n(10, 5));
    }
    if (board) pillow(m, V(0, .03f, 0), EX * .14f, UP * .016f, EZ * .78f, .25f, y.n(14, 6), y.n(6, 3), y.B);
    worm(m, { hip - UP * .06f, mix(hip, chest, .45f), chest, mix(chest, nk, .62f), nk }, { .13f, .165f, .185f, .12f, .06f }, y.n(16, 7), y.n(14, 5), coat_);
    hose(m, { nk - UP * .03f, head }, { .06f, .06f }, n, SKIN * .9f);
    orb(m, head, .105f, y.n(14, 6), y.n(10, 5), [&](vec3) { return SKIN; });
    net(m, y.n(16, 7), y.n(8, 4), true, BODY, [&](float u, float t) { const float h = lerpf(-.15f, PI * .5f, t); const vec3 e = round_(2 * PI * u); return head + V(0, .012f, .012f) + (e * cosf(h) + UP * sinf(h)) * .127f; }, [&](float, float, vec3, vec3) { return y.C; }); // a helmet
    net(m, y.n(12, 5), 2, false, -EZ, [&](float u, float t) { const vec3 e = firstHit(lerpf(-1.15f, 1.15f, u)); return head + e * .122f + UP * lerpf(-.035f, .035f, t); }, [&](float, float, vec3, vec3) { return V(.94f, .56f, .16f); }); // and goggles
    spread(y.m, one, o, yaw, 1);
}
static void piste(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[PI_WHAT], many = (int)v[PI_MANY];
    const float W = v[PI_WIDE], snow = v[PI_SNOW];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 163);
    Yard y = { m, r, fine, v[PI_LIT] > .5f, 1, q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, SNOW = V(.94f, .96f, 1.0f), WOOD = V(.42f, .28f, .17f), GLASS = V(.16f, .24f, .30f);
    auto S = [&](int i, int j) { return spot(i, j, 97, sd); };
    auto drift = [&](vec3 c, vec3 R, u32 s) { // a soft heap of it
        net(m, y.n(26, 9), y.n(9, 4), true, UP, [&](float u, float t) { const vec3 d = round_(2 * PI * u); const float k = 1 - t; return c + V(d.x * R.x, 0, d.z * R.z) * (k * (1 + .35f * bumpy(d, 1.6f, s))) + UP * (R.y * (1 - k * k) * (1 + .3f * bumpy(d * k, 2, s + 1))); }, [&](float, float, vec3, vec3 n) { return SNOW * (.86f + .14f * n.y); });
    };
    if (what == PI_STATION) { // the chairs go round the big wheel and up again, toward -z
        const float w = 2.6f * W;
        slab(y, -w - 4.6f, w + 4.6f, -.3f, .06f, -7, 5, CONCRETE);
        for (int g = -1; g <= 1; g += 2) hose(m, { V(g * .7f, 0, 1.6f), V(g * .5f, 3.6f, 1.3f), V(0, 4.9f, 1.0f) }, { .34f, .28f, .3f }, y.n(12, 5), B);
        pillow(m, V(0, 5.35f, -.4f), EX * (1.35f * W), UP * .62f, EZ * 4.3f, .30f, y.n(26, 10), y.n(12, 5), A); // the motor is in there
        slab(y, -1.37f * W, 1.37f * W, 5.02f, 5.26f, -3.6f, 2.8f, SNOW * .95f);
        turned(m, V(0, 4.15f, .9f), UP, { { 0, w - .12f, STEEL * .6f }, { 0, w, STEEL * .7f }, { .07f, w - .09f, C }, { .16f, w - .09f, C }, { .23f, w, STEEL * .7f }, { .23f, w - .12f, STEEL * .6f }, { .16f, w - .30f, STEEL * .6f }, { .07f, w - .30f, STEEL * .5f }, { 0, w - .12f, STEEL * .5f } }, y.n(44, 14));
        for (int k = 0; k < 8; k++) bar(m, V(0, 4.26f, .9f), V(0, 4.26f, .9f) + round_(k * PI / 4) * (w - .2f), .07f, y.n(5, 3), STEEL * .8f);
        turned(m, V(0, 4.0f, .9f), UP, { { 0, .34f, STEEL * .5f }, { 1.0f, .34f, STEEL * .7f } }, y.n(14, 6));
        for (int g = -1; g <= 1; g += 2) { // the rope, over rollers, and chairs on it
            bar(m, V(g * w, 4.27f, .9f), V(g * w, 4.48f, -4.3f), .035f, y.n(5, 3), INKY), bar(m, V(g * w, 4.48f, -4.3f), V(g * w, 8.9f, -12), .035f, y.n(5, 3), INKY); // up to the first pole of a chairlift
            bar(m, V(g * 1.0f, 4.9f, -3.2f), V(g * w, 4.62f, -3.2f), .10f, y.n(6, 3), B);
            for (int k = 0; k < y.n(5, 2); k++) turned(m, V(g * w - .05f, 4.34f, -4.2f + k * .5f), EX, { { 0, 0, STEEL }, { 0, .15f, STEEL }, { .1f, .15f, STEEL }, { .1f, 0, STEEL } }, y.n(12, 6));
            const vec3 h = V(g * w, g > 0 ? 5.4f : 4.36f, g > 0 ? -5.9f : -1.2f);
            hose(m, { h, h + V(0, -.5f, .22f), h + V(0, -2.2f, .24f) }, { .04f }, y.n(6, 3), STEEL);
            brick(m, h + V(0, -3.0f, -.05f), EX * 1.0f, UP * .05f, EZ * .24f, A), brick(m, h + V(0, -2.66f, .20f), EX * 1.0f, UP * .26f, EZ * .035f, A);
            for (int e = -1; e <= 1; e += 2) hose(m, { h + V(0, -2.2f, .24f), h + V(e * 1.0f, -2.3f, .24f), h + V(e * 1.0f, -2.95f, .16f) }, { .032f }, y.n(5, 3), STEEL);
            guard(y, { V(g * (w + 1.5f), .06f, -6.6f), V(g * (w + 1.5f), .06f, -3), V(g * (w + 1.5f), .06f, .6f) }, 1.0f, B);
        }
        slab(y, w + 2.0f, w + 4.4f, 0, 2.5f, .6f, 3.4f, WOOD * 1.25f), slab(y, w + 1.8f, w + 4.6f, 2.5f, 2.66f, .3f, 3.7f, INKY * 2); // whoever runs it sits here
        panes(y, V(w + 2.1f, 1.0f, .6f), EX * 2.2f, UP * 1.2f, -EZ, 2, 1, GLASS, .9f), panes(y, V(w + 2.0f, 1.0f, .7f), EZ * 2.6f, UP * 1.2f, -EX, 2, 1, GLASS, .9f);
        if (snow > .1f) pillow(m, V(0, 5.95f, -.4f), EX * (1.15f * W), UP * (.18f + .2f * snow), EZ * 3.9f, .5f, y.n(24, 9), y.n(8, 4), SNOW), pillow(m, V(w + 3.2f, 2.7f, 2.0f), EX * 1.4f, UP * (.1f + .2f * snow), EZ * 1.7f, .4f, y.n(16, 7), y.n(6, 3), SNOW);
    } else if (what == PI_LODGE) { // stone below, wood above, and a roof the snow stays on
        const float X = 11 * W, D = 7;
        slab(y, -X, X, 0, 3.2f, -D, D, CONCRETE * .86f);
        for (int i = 0; i < y.n(120, 0); i++) { const float x = r(-X + .5f, X - .5f), h = r(.25f, 2.95f), s = r(.2f, .5f); brick(m, V(x, h, -D - .02f), EX * s, UP * (s * .42f), EZ * .05f, V(.55f, .52f, .48f) * r(.7f, 1.15f)); }
        slab(y, -X, X, 3.2f, 8.8f, -D, D, A);
        for (int k = 0; k < y.n(13, 4); k++) for (int g = -1; g <= 1; g += 2) slab(y, -X - .03f, X + .03f, 3.3f + k * 5.4f / y.n(13, 4), 3.36f + k * 5.4f / y.n(13, 4), g * D, g * (D + .04f), A * .72f);
        gableRoof(y, -X - .9f, X + .9f, -D - 1.5f, D + 1.5f, 7.9f, 5.2f, B, A);
        if (snow > .05f) gableRoof(y, -X - .75f, X + .75f, -D - 1.35f, D + 1.35f, 8.0f + .55f * snow, 5.2f, SNOW, SNOW * .95f);
        for (int f = 0; f < 2; f++) {
            const float h = 3.3f + f * 2.8f;
            panes(y, V(-X + .8f, h + .55f, -D - .04f), EX * (2 * X - 1.6f), UP * 1.75f, -EZ, 8, 1, GLASS, .75f), panes(y, V(-X + .8f, h + .55f, D + .04f), EX * (2 * X - 1.6f), UP * 1.75f, EZ, 8, 1, GLASS, .6f);
            for (int g = -1; g <= 1; g += 2) panes(y, V(g * X, h + .55f, -D + .6f), EZ * (2 * D - 1.2f), UP * 1.75f, EX * (float)g, 5, 1, GLASS, .7f);
            slab(y, -X, X, h - .12f, h + .02f, -D - 1.5f, -D, WOOD); // balconies
            slab(y, -X, X, h + .92f, h + 1.02f, -D - 1.5f, -D - 1.38f, WOOD * 1.1f);
            for (int k = 0; k < y.n(44, 9); k++) slab(y, lerpf(-X + .1f, X - .1f, k / (y.n(44, 9) - 1.0f)) - .055f, lerpf(-X + .1f, X - .1f, k / (y.n(44, 9) - 1.0f)) + .055f, h, h + .92f, -D - 1.47f, -D - 1.41f, WOOD * 1.25f);
            for (int k = 0; k < y.n(9, 0); k++) for (int j = 0; j < 3; j++) orb(m, V(lerpf(-X + 1.2f, X - 1.2f, k / 8.0f) + (j - 1) * .3f, h + 1.12f, -D - 1.44f), .17f, 6, 4, [&](vec3 e) { return (j & 1 ? C : V(.20f, .36f, .18f)) * (.85f + .2f * e.y); });
        }
        for (int k = 0; k < 5; k++) { const float x = lerpf(-X + .3f, X - .3f, k / 4.0f); bar(m, V(x, 0, -D - 1.42f), V(x, 8, -D - 1.42f), .13f, y.n(6, 4), WOOD * .85f); }
        slab(y, -1.3f, 1.3f, 0, 2.5f, -D - .1f, -D + .1f, WOOD * .7f), slab(y, -1.1f, -.06f, .1f, 2.35f, -D - .14f, -D, WOOD * 1.1f), slab(y, .06f, 1.1f, .1f, 2.35f, -D - .14f, -D, WOOD * 1.1f);
        panes(y, V(-X + .8f, .8f, -D - .04f), EX * (X - 2.4f), UP * 1.5f, -EZ, 3, 1, GLASS, .9f), panes(y, V(1.8f, .8f, -D - .04f), EX * (X - 2.4f), UP * 1.5f, -EZ, 3, 1, GLASS, .9f);
        for (int g = -1; g <= 1; g += 2) { slab(y, g * 6 - .6f, g * 6 + .6f, 9, 14.4f, 1.6f, 2.8f, CONCRETE * .8f); slab(y, g * 6 - .75f, g * 6 + .75f, 14.4f, 14.6f, 1.45f, 2.95f, CONCRETE * .6f); if (snow > .1f) pillow(m, V(g * 6.0f, 14.7f, 2.2f), EX * .72f, UP * .22f, EZ * .72f, .5f, y.n(12, 6), y.n(6, 3), SNOW); }
        slab(y, -X, X, -.1f, .16f, -D - 6.5f, -D, WOOD * .9f); // where people sit in the sun
        for (int k = 0; k < tmin(many, 8); k++) { const float x = lerpf(-X + 1.6f, X - 1.6f, (k + .5f) / tmin(many, 8)), z = -D - 4.3f + (k & 1) * .9f; if (fabsf(x) < 1.5f) continue; slab(y, x - .9f, x + .9f, .84f, .92f, z - .4f, z + .4f, WOOD * 1.5f); for (int g = -1; g <= 1; g += 2) slab(y, x - .9f, x + .9f, .54f, .60f, z + g * .72f - .15f, z + g * .72f + .15f, WOOD * 1.4f), slab(y, x + g * .6f - .05f, x + g * .6f + .05f, .16f, .84f, z - .75f, z + .75f, WOOD); }
    } else if (what == PI_GUN) { // it makes what did not fall
        const float R = .95f;
        const vec3 c = V(0, 2.9f, 0), d = norm(V(0, .38f, -1));
        for (int k = 0; k < 3; k++) { const float a = PI * .5f + k * 2 * PI / 3; hose(m, { round_(a) * 1.5f + UP * .06f, UP * 1.1f }, { .08f, .11f }, y.n(8, 4), B), turned(m, round_(a) * 1.5f, UP, { { 0, .26f, B * .8f }, { .08f, .26f, B * .8f }, { .08f, 0, B * .8f } }, y.n(12, 6)); }
        turned(m, UP * .9f, UP, { { 0, .16f, B }, { 1.0f, .14f, B } }, y.n(12, 6));
        for (int g = -1; g <= 1; g += 2) hose(m, { UP * 1.85f, V(g * (R + .16f), 2.1f, 0), V(g * (R + .16f), 2.9f, 0), V(g * (R - .05f), 2.9f, 0) }, { .08f }, y.n(7, 4), B);
        turned(m, c - d * 1.0f, d, { { 0, R * .55f, INKY * 2 }, { 0, R * .92f, A * .8f }, { .3f, R, A }, { 1.5f, R * .92f, A }, { 1.5f, R * 1.02f, WHITISH }, { 1.9f, R * .98f, WHITISH }, { 1.9f, R * .82f, STEEL }, { 1.5f, R * .8f, INKY * 1.4f }, { 1.2f, 0, INKY * 1.4f } }, y.n(36, 12));
        for (int k = 0; k < y.n(24, 0); k++) { const float a = 2 * PI * k / 24; const vec3 u = norm(cross(d, EX)), e = EX * cosf(a) + u * sinf(a); bar(m, c + d * .88f + e * (R * .90f), c + d * .98f + e * (R * .86f), .022f, 4, V(.80f, .66f, .30f)); }
        slab(y, -.4f, .4f, 1.3f, 1.95f, .35f, .75f, A * .9f);
        for (int k = 0; y.lit && k < y.n(9000, 1400); k++) { // flake by flake, coming down further on
            const float t = powf(r(), .8f), L = r(12, 17), a = r(0, 2 * PI), w = lerpf(R * .75f, 2.7f, powf(t, .8f)) * sqrtf(r()), s = lerpf(.03f, .06f, t) * r(.6f, 1.4f) * (fine ? 1 : 2.4f);
            const vec3 v_ = norm(d - UP * (1.0f * t)), p = c + d * (1.0f + L * t) - UP * (6.6f * t * t * (L / 13)) + EX * (cosf(a) * w) + UP * (sinf(a) * w * .8f);
            if (p.y < .02f) continue;
            const vec3 q = norm(V(r(-1, 1), r(-1, 1), r(-1, 1)) + EX * .01f), l = v_ * (s * lerpf(4.5f, 1.3f, t));
            const vec3 col = SNOW * r(.92f, 1.05f), at_[3] = { p - l, p + q * (s * 1.4f), p + l }, up[3] = { UP, UP, UP }, c3[3] = { col, col, col };
            soft(m, at_, up, c3);
        }
    } else if (what == PI_GATES) {
        for (int i = 0; i < many; i++) {
            const vec3 col = i & 1 ? B : A;
            const float z = -(float)i * 9, x = (i & 1 ? 2.6f : -2.6f) * W;
            for (int g = -1; g <= 1; g += 2) {
                const vec3 a = V(x + g * 1.1f, -.2f, z), b = V(x + g * 2.0f, -.2f, z);
                bar(m, a, a + UP * 2.0f, .022f, y.n(6, 3), col), bar(m, b, b + UP * 2.0f, .022f, y.n(6, 3), col);
                for (int s = -1; s <= 1; s += 2) m.quad(a + V(0, 1.05f, s * .004f), b + V(0, 1.05f, s * .004f), b + V(0, 1.75f, s * .004f), a + V(0, 1.75f, s * .004f), col * (s < 0 ? 1 : .85f), EZ * (float)s);
            }
        }
    } else if (what == PI_JUMP) { // they come down toward -z and leave the ground at its end
        const float w = 2.1f * W, z0 = -22, z1 = 48, h0 = 9, H = 46;
        auto at = [&](float t) { const float k = t < .12f ? -.008f * (.12f - t) / .12f : 0; return V(0, h0 + (H - h0) * (powf(smooth(-.25f, 1.05f, t) / smooth(-.25f, 1.05f, 1.0f), 1.55f) - powf(smooth(-.25f, 1.05f, 0.0f) / smooth(-.25f, 1.05f, 1.0f), 1.55f)) + k, lerpf(z0, z1, t)); };
        const int n = y.n(44, 14);
        for (int g = -1; g <= 1; g += 2) {
            net(m, 1, n, false, EX * (float)g, [&](float u, float t) { return at(t) + V(g * w, lerpf(-1.5f, .85f, u), 0); }, [&](float, float, vec3, vec3) { return B; });
            net(m, 1, n, false, EX * (float)-g, [&](float u, float t) { return at(t) + V(g * (w - .18f), lerpf(0, .85f, u), 0); }, [&](float, float, vec3, vec3) { return B * .9f; });
            net(m, 1, n, false, UP, [&](float u, float t) { return at(t) + V(g * (w - .18f * u), .85f, 0); }, [&](float, float, vec3, vec3) { return A; });
            net(m, 1, n, false, UP, [&](float u, float t) { return at(t) + V(g * .32f + (u - .5f) * .13f, .012f, 0); }, [&](float, float, vec3, vec3) { return V(.55f, .70f, .86f); }); // the tracks
        }
        net(m, 1, n, false, UP, [&](float u, float t) { return at(t) + EX * lerpf(-w, w, u); }, [&](float, float, vec3, vec3) { return SNOW; });
        net(m, 1, n, false, -UP, [&](float u, float t) { return at(t) + V(lerpf(-w, w, u), -1.5f, 0); }, [&](float, float, vec3, vec3) { return B * .6f; });
        slab(y, -w, w, h0 - 1.5f, h0, z0 - .06f, z0, A), slab(y, -w - .5f, w + .5f, 0, h0 - 1.5f, z0, z0 + 6, CONCRETE);
        for (int k = 0; k < 4; k++) { // what holds it up
            const vec3 p = at(.30f + k * .16f) - UP * 1.5f;
            for (int g = -1; g <= 1; g += 2) bar(m, V(g * (w + 1.6f + k * .4f), 0, p.z), p + EX * (g * w * .9f), .34f, y.n(8, 4), C);
            for (int j = 1; j < 4; j++) { const float t = j / 4.0f, e = lerpf(w + 1.6f + k * .4f, w * .9f, t); bar(m, V(-e, p.y * t, p.z), V(e, p.y * t, p.z), .16f, y.n(6, 3), C * .9f); if (fine) { const float e1 = lerpf(w + 1.6f + k * .4f, w * .9f, t - .25f); bar(m, V(-e1, p.y * (t - .25f), p.z), V(e, p.y * t, p.z), .11f, 4, C * .85f); } }
        }
        slab(y, -3.4f, 3.4f, 0, H + 1.4f, z1, z1 + 6.5f, CONCRETE * 1.08f), slab(y, -5, 5, H + 1.4f, H + 5.6f, z1 - 2.4f, z1 + 8, A), slab(y, -5.4f, 5.4f, H + 5.6f, H + 6.1f, z1 - 2.8f, z1 + 8.4f, B);
        for (int g = -1; g <= 1; g += 2) panes(y, V(g * 5.0f, H + 2.2f, z1 - 2), EZ * 9.6f, UP * 2.4f, EX * (float)g, 6, 1, GLASS, .9f);
        panes(y, V(-4.7f, H + 2.2f, z1 - 2.4f), EX * 9.4f, UP * 2.4f, -EZ, 6, 1, GLASS, .9f);
        if (snow > .1f) pillow(m, V(0, H + 6.2f, z1 + 2.8f), EX * 5.2f, UP * (.2f + .3f * snow), EZ * 5.4f, .35f, y.n(20, 8), y.n(6, 3), SNOW);
        bar(m, V(0, H + 6, z1 + 4), V(0, H + 13, z1 + 4), .12f, 5, STEEL), glim(y, V(0, H + 13.2f, z1 + 4), .3f, V(1, .22f, .14f));
        for (int k = 0; k < 6 && y.lit; k++) { const vec3 p = at(.1f + k * .15f); for (int g = -1; g <= 1; g += 2) bar(m, p + V(g * w, .8f, 0), p + V(g * (w + .1f), 3.6f, 0), .05f, 4, STEEL), glim(y, p + V(g * w, 3.7f, 0), .2f, V(1, .96f, .85f)); }
    } else if (what == PI_SKIERS) {
        for (int i = 0; i < tmin(many, 6); i++) {
            const vec3 coat_ = i % 3 == 0 ? A : i % 3 == 1 ? C : V(A.z, A.y, A.x);
            skier(y, V((i % 3 - (tmin(many, 3) - 1) * .5f) * 2.1f * W + (i ? r(-.3f, .3f) : 0), 0, (i / 3) * 2.8f + (i ? r(-.8f, .8f) : 0)), i ? r(-.45f, .45f) : 0, coat_, S(i, 2) < .5f ? V(.14f, .15f, .19f) : B * .55f, i % 3 == 2, i ? S(i, 4) : .5f);
        }
    } else if (what == PI_RACK) { // while their owners have lunch
        slab(y, -2.2f * W, 2.2f * W, .98f, 1.08f, -.05f, .05f, WOOD);
        for (int g = -1; g <= 1; g += 2) slab(y, g * 2.1f * W - .06f, g * 2.1f * W + .06f, 0, 1.12f, -.06f, .06f, WOOD * .9f), slab(y, g * 2.1f * W - .05f, g * 2.1f * W + .05f, 0, .09f, -.6f, .6f, WOOD * .8f);
        const int n = tmin(many, 16);
        for (int i = 0; i < n; i++) {
            const float x = lerpf(-1.95f, 1.95f, (i + .5f) / n) * W, h = r(1.55f, 1.8f);
            const vec3 col = i % 4 == 0 ? A : i % 4 == 1 ? B : i % 4 == 2 ? C : V(C.z, C.x, C.y), f = V(x, .0f, -.34f), d = norm(V(r(-.03f, .03f), 1.08f, .285f)), o = norm(cross(EX, d));
            const bool board = i % 5 == 3;
            if (board) pillow(m, f + d * (h * .45f), EX * .13f, d * (h * .45f), o * .012f, .28f, y.n(14, 6), y.n(6, 3), col);
            else for (int g = -1; g <= 1; g += 2) { brick(m, f + EX * (g * .05f) + d * (h * .5f), EX * .043f, d * (h * .5f), o * .011f, col), brick(m, f + EX * (g * .05f) + d * (h + .06f) + o * .03f * (o.z < 0 ? 1.0f : -1.0f), EX * .034f, d * .07f, o * .010f, col * .9f), brick(m, f + EX * (g * .05f) + d * (h * .46f) + o * (o.z < 0 ? .04f : -.04f), EX * .03f, d * .15f, o * .03f, INKY); }
        }
    } else if (what == PI_SNOWMAN) {
        const float R[3] = { .62f, .44f, .30f }, h[3] = { .52f, 1.36f, 1.98f };
        for (int k = 0; k < 3; k++) net(m, y.n(30, 9), y.n(18, 6), true, BODY, [&](float u, float t) { const float b = PI * (t - .5f); const vec3 e = round_(2 * PI * u) * cosf(b) + UP * sinf(b); return UP * h[k] + V(e.x, e.y * .94f, e.z) * (R[k] * (1 + .035f * bumpy(e + EX * (3.0f * k), 2.4f, sd))); }, [&](float, float, vec3 p, vec3 n) { return SNOW * (.88f + .10f * n.y + .05f * bumpy(p, 5, sd)); }); // rolled
        for (int g = -1; g <= 1; g += 2) {
            orb(m, V(g * .10f, 2.06f, -.275f), .034f, 8, 6, [&](vec3) { return INKY; });
            const vec3 a = V(g * .38f, 1.46f, 0), b = V(g * 1.0f, 1.80f, -.12f); // arms stuck into it
            hose(m, { a - norm(b - a) * .12f, a, b }, { .03f, .026f, .014f }, y.n(6, 3), WOOD);
            for (int k = -1; k <= 1; k++) bar(m, b - (b - a) * .04f, b + V(g * .12f, .10f + k * .08f, k * .07f), .010f, 3, WOOD);
        }
        turned(m, V(0, 1.98f, -.27f), norm(V(.05f, -.05f, -1)), { { 0, .045f, V(.95f, .45f, .10f) }, { .30f, 0, V(.95f, .45f, .10f) } }, y.n(10, 5));
        for (int k = 0; k < 5 && fine; k++) { const float a = -.5f + k * .25f; orb(m, V(sinf(a) * .22f, 1.86f - .05f * cosf(a * 3), -.262f + .05f * fabsf(a)), .018f, 6, 4, [&](vec3) { return INKY; }); }
        for (int k = 0; k < 3; k++) orb(m, V(0, 1.20f + k * .16f, -.425f + .03f * fabsf(k - 1.0f)), .035f, 8, 6, [&](vec3) { return INKY; });
        donut(m, V(0, 1.735f, 0), EX, EZ, .25f, .062f, y.n(24, 10), y.n(8, 4), [&](vec3) { return A; });
        hose(m, { V(.12f, 1.73f, -.27f), V(.17f, 1.55f, -.44f), V(.19f, 1.20f, -.50f) }, { .055f, .06f, .055f }, y.n(8, 4), A);
        turned(m, V(0, 2.20f, .02f), norm(V(.10f, 1, .05f)), { { 0, 0, INKY }, { 0, .34f, INKY }, { .03f, .34f, INKY * 1.4f }, { .03f, .21f, B }, { .09f, .21f, INKY }, { .38f, .22f, INKY * 1.4f }, { .38f, 0, INKY } }, y.n(22, 9));
    } else if (what == PI_PARK) {
        auto wedge = [&](float x, float z, float w, float L, float H, float lip) { // up toward -z, straight down behind
            const int n = y.n(12, 5);
            auto up = [&](float t) { return V(0, H * powf(t, 1.7f), z + L * .5f - L * t); };
            net(m, 1, n, false, UP, [&](float u, float t) { return up(t) + EX * (x + lerpf(-w, w, u) * lerpf(1.12f, 1, t)); }, [&](float, float t, vec3, vec3) { return SNOW * (.94f + .05f * t); });
            for (int g = -1; g <= 1; g += 2) net(m, 1, n, false, EX * (float)g, [&](float u, float t) { const vec3 p = up(t); return V(x + g * w * lerpf(1.12f, 1, t) + g * .4f * (1 - u) * p.y, p.y * u, p.z); }, [&](float, float, vec3, vec3) { return SNOW * .86f; });
            m.quad(V(x - w - .4f * H, 0, z - L * .5f - lip), V(x + w + .4f * H, 0, z - L * .5f - lip), V(x + w, H, z - L * .5f), V(x - w, H, z - L * .5f), SNOW * .80f, -EZ);
            for (int g = -1; g <= 1; g += 2) m.tri(V(x + g * (w + .4f * H), 0, z - L * .5f), V(x + g * w, H, z - L * .5f), V(x + g * (w + .4f * H), 0, z - L * .5f - lip), SNOW * .84f, EX * (float)g);
            m.quad(V(x - w, H + .012f, z - L * .5f), V(x + w, H + .012f, z - L * .5f), V(x + w, H - .06f, z - L * .5f + .28f), V(x - w, H - .06f, z - L * .5f + .28f), V(.20f, .45f, .85f), UP + EZ * .3f);
        };
        wedge(-5, 4, 2.4f * W, 6, 2.3f, .5f), wedge(-5, -12, 1.8f * W, 4.5f, 1.5f, .4f);
        slab(y, -.8f, .8f, 0, .75f, -4, 6, B), slab(y, -.86f, .86f, .75f, .81f, -4.05f, 6.05f, A);
        hose(m, { V(4, 0, 8), V(4, .75f, 7.6f), V(4, .75f, 3), V(4, 1.45f, 1), V(4, 1.45f, -4), V(4, 0, -5.2f) }, { .075f }, y.n(10, 4), C);
        for (float z : { 6.0f, -1.0f }) bar(m, V(4, 0, z), V(4, z > 0 ? .75f : 1.45f, z), .06f, y.n(6, 3), STEEL);
        for (int g = -1; g <= 1; g += 2) for (int k = 0; k < 4; k++) { const vec3 p = V(g * 9.0f, 0, -14 + k * 8.0f); bar(m, p, p + UP * 1.7f, .025f, 4, A); for (int s = -1; s <= 1; s += 2) m.tri(p + V(0, 1.7f, s * .004f), p + V(0, 1.3f, s * .004f), p + V(g * -.55f, 1.5f, s * .004f), A, EZ * (float)s); }
    } else if (what == PI_MAP) {
        const float w = 2.6f * W;
        for (int g = -1; g <= 1; g += 2) slab(y, g * w - .1f, g * w + .1f, 0, 3.7f, -.1f, .1f, WOOD);
        slab(y, -w, w, 1.1f, 3.4f, -.06f, .06f, WOOD * 1.15f), slab(y, -w - .25f, w + .25f, 3.7f, 3.82f, -.4f, .4f, WOOD * .8f);
        if (snow > .1f) pillow(m, V(0, 3.86f, 0), EX * (w + .22f), UP * (.06f + .14f * snow), EZ * .38f, .4f, y.n(20, 8), y.n(6, 3), SNOW);
        Can c = { y, V(0, 1.2f, -.062f), -EX, -EZ, .003f, 0 };
        const float X = w - .12f, H = 2.1f;
        auto flat = [](vec3 k) { return [k](P2) { return k; }; };
        c.quad({ -X, 0 }, { X, 0 }, { X, H }, { -X, H }, 0, [&](P2 p) { return mix(V(.86f, .93f, 1), V(.40f, .62f, .90f), p.y / H); });
        for (int k = 0; k < 3; k++) { const float t = X * (-.55f + k * .55f), h = H * (.80f + .12f * (k == 1)); c.tri({ t - X * .55f, .12f }, { t + X * .55f, .12f }, { t, h }, 1 + k * .5f, flat(SNOW * (1 - .05f * k))); c.tri({ t, h }, { t + X * .55f, .12f }, { t + X * .12f, .12f }, 1.2f + k * .5f, flat(V(.74f, .82f, .92f))); }
        const vec3 run[4] = { V(.16f, .42f, .86f), V(.86f, .16f, .16f), V(.08f, .08f, .10f), V(.16f, .60f, .28f) };
        for (int k = 0; k < 6; k++) { const float t = X * (-.62f + k * .25f); c.stroke({ { t * .8f, H * (.72f + .08f * sinf(k * 2.0f)) }, { t + .16f, H * .55f }, { t - .10f, H * .36f }, { t + .12f, .16f } }, .022f, 4 + k * .1f, flat(run[k % 4]), true); c.disc({ t + .16f, H * .55f }, .06f, .06f, 5, flat(run[k % 4]), 14); }
        for (int k = 0; k < 3; k++) { const vec3 col = run[k]; const vec3 o = V(w + .9f, 2.4f - k * .42f, 0); slab(y, o.x - .75f, o.x + .55f, o.y - .15f, o.y + .15f, -.12f, -.08f, col); for (int s = -1; s <= 1; s += 2) m.tri(o + V(.55f, .22f, s < 0 ? -.12f : -.08f), o + V(.55f, -.22f, s < 0 ? -.12f : -.08f), o + V(.90f, 0, s < 0 ? -.12f : -.08f), col, EZ * (float)s); } // which way to which run
        bar(m, V(w + .9f, 0, 0), V(w + .9f, 2.8f, 0), .06f, y.n(8, 4), WOOD);
    } else if (what == PI_IGLOO) {
        const float R = 2.2f * W;
        const int rows = y.n(7, 4);
        for (int j = 0; j < rows; j++) { // laid in a ring, each row leaning in a bit more
            const float a0 = PI * .5f * j / rows, a1 = PI * .5f * (j + 1) / rows;
            const int n = tmax(3, (int)(y.n(22, 10) * cosf(a0)));
            for (int i = 0; i < n; i++) {
                const float g0 = 2 * PI * (i + .5f * (j & 1)) / n + .012f, g1 = 2 * PI * (i + 1 + .5f * (j & 1)) / n - .012f;
                if (j < rows * .35f && fabsf(sinf((g0 + g1) * .5f) + 1) < .06f) continue; // the way in
                auto P = [&](float g, float a, float k) { return (round_(g) * cosf(a) + UP * sinf(a)) * (R * k); };
                const float u0 = a0 + .012f, u1 = j == rows - 1 ? a1 : a1 - .006f;
                const vec3 col = SNOW * (.88f + .12f * S(i, j));
                m.quad(P(g0, u0, 1), P(g1, u0, 1), P(g1, u1, 1), P(g0, u1, 1), col, P((g0 + g1) * .5f, (u0 + u1) * .5f, 1));
                if (fine) m.quad(P(g0, u1, 1), P(g1, u1, 1), P(g1, u1, .9f), P(g0, u1, .9f), col * .8f, UP), m.quad(P(g0, u0, 1), P(g0, u1, 1), P(g0, u1, .9f), P(g0, u0, .9f), col * .72f, V(sinf(g0), 0, -cosf(g0))), m.quad(P(g1, u0, 1), P(g1, u1, 1), P(g1, u1, .9f), P(g1, u0, .9f), col * .72f, V(-sinf(g1), 0, cosf(g1)));
            }
        }
        net(m, y.n(24, 10), y.n(10, 5), true, BODY, [&](float u, float t) { const float a = PI * .5f * t; return (round_(2 * PI * u) * cosf(a) + UP * sinf(a)) * (R * .955f); }, [&](float, float, vec3, vec3) { return V(.66f, .76f, .88f); });
        for (int g = 0; g < 2; g++) net(m, y.n(12, 6), 1, false, g ? -UP : UP, [&](float u, float t) { const float a = PI * u, k = g ? .52f : .72f; return V(-cosf(a) * k, sinf(a) * k * 1.35f, lerpf(-R * .85f, -R - 1.2f, t)); }, [&](float, float, vec3, vec3) { return SNOW * (g ? .7f : .95f); });
        for (int i = 0; i < y.n(12, 6); i++) { const float a = PI * i / y.n(12, 6), b = PI * (i + 1) / y.n(12, 6); auto P = [&](float t, float k) { return V(-cosf(t) * k, sinf(t) * k * 1.35f, -R - 1.2f); }; m.quad(P(a, .52f), P(b, .52f), P(b, .72f), P(a, .72f), SNOW, -EZ); m.glow = y.lit; const vec3 back = EZ * 1.1f; m.tri(V(0, 0, -R - 1.2f) + back, P(a, .52f) + back, P(b, .52f) + back, y.lit ? V(.98f, .66f, .28f) : V(.10f, .12f, .17f), -EZ); m.glow = false; }
        drift(V(R * .8f, 0, .4f), V(1.3f, .55f, 1.5f), sd), drift(V(-R * .85f, 0, .9f), V(1.2f, .5f, 1.3f), sd + 4);
    } else if (what == PI_JUMPER) { // lies on the air, skis in a V
        const int n = y.n(12, 5);
        const vec3 F = norm(V(0, .30f, -1)), U = norm(V(0, 1, .30f)), SKIN = V(.80f, .60f, .48f), DARK = V(.10f, .10f, .13f); // along the body, and its back
        const vec3 hip = V(0, 1.0f, 0), chest = hip + F * .48f + U * .03f, nk = chest + F * .20f + U * .02f, head = nk + F * .13f + U * .05f;
        for (int g = -1; g <= 1; g += 2) {
            const vec3 h = hip + EX * (g * .09f), foot = hip - F * .80f - U * .20f + EX * (g * .27f), knee = mix(h, foot, .5f) - U * .02f;
            const vec3 sd_ = norm(V(g * .18f, .10f, -1)), up = norm(UP - sd_ * dot(UP, sd_)), across = cross(sd_, up), mid = foot - up * .13f + sd_ * .10f; // a ski, 2.4 m of it
            brick(m, mid, across * .055f, up * .012f, sd_ * 1.2f, B);
            const vec3 t = mid + sd_ * 1.2f;
            m.quad(t - across * .055f, t + across * .055f, t + sd_ * .18f + up * .07f + across * .03f, t + sd_ * .18f + up * .07f - across * .03f, B * 1.05f, up), m.quad(t - across * .055f, t + across * .055f, t + sd_ * .18f + up * .07f + across * .03f, t + sd_ * .18f + up * .07f - across * .03f, B * .7f, -up);
            pillow(m, foot - up * .05f + sd_ * .04f, across * .06f, up * .075f, sd_ * .15f, .35f, n, y.n(6, 3), DARK); // its toe is held, its heel is free
            hose(m, { foot, mix(foot, knee, .5f), knee, h }, { .075f, .085f, .085f, .12f }, n, A);
            const vec3 sh = chest + EX * (g * .19f) + F * .05f, el = sh - F * .28f + EX * (g * .10f) - U * .03f, hand = el - F * .25f - EX * (g * .01f); // arms back, along the body
            hose(m, { sh, el, hand }, { .075f, .06f, .048f }, n, A), orb(m, hand - F * .03f, .055f, n, y.n(7, 4), [&](vec3) { return DARK; });
        }
        worm(m, { hip - F * .08f, mix(hip, chest, .45f), chest, mix(chest, nk, .62f), nk }, { .12f, .15f, .18f, .12f, .06f }, y.n(16, 7), y.n(14, 5), A);
        hose(m, { nk - F * .04f, head }, { .06f, .06f }, n, SKIN * .9f), orb(m, head, .105f, y.n(14, 6), y.n(10, 5), [&](vec3) { return SKIN; });
        const vec3 X = EX, L = norm(V(0, .05f, -1)); // looks where it goes
        net(m, y.n(16, 7), y.n(8, 4), true, BODY, [&](float u, float t) { const float h = lerpf(-.15f, PI * .5f, t); const vec3 e = round_(2 * PI * u); return head + UP * .012f + (e * cosf(h) + UP * sinf(h)) * .127f; }, [&](float, float, vec3, vec3) { return C; });
        net(m, y.n(12, 5), 2, false, L, [&](float u, float t) { const float a = lerpf(-1.15f, 1.15f, u); return head + (L * cosf(a) + X * sinf(a)) * .122f + UP * lerpf(-.035f, .035f, t); }, [&](float, float, vec3, vec3) { return V(.94f, .56f, .16f); });
    } else { // so that nobody goes over the edge
        const int n = tmax(1, many);
        for (int i = 0; i <= n; i++) bar(m, V((i - n * .5f) * 2.5f, -.1f, 0), V((i - n * .5f) * 2.5f, 1.55f, 0), .03f, y.n(6, 3), B);
        const int nx = y.n(n * 10, n * 2), ny = y.n(6, 3);
        const float L = n * 2.5f;
        auto at = [&](float u, float h) { const float t = u * n - floorf(u * n); return V((u - .5f) * L, h - .16f * 4 * t * (1 - t) * h, .12f * sinf(t * PI)); };
        for (int j = 0; j <= ny; j++) for (int i = 0; i < y.n(n * 4, n * 2); i++) bar(m, at(i / (float)y.n(n * 4, n * 2), .12f + 1.3f * j / ny), at((i + 1.0f) / y.n(n * 4, n * 2) - 1e-4f, .12f + 1.3f * j / ny), .012f, 3, A);
        for (int i = 1; i < nx; i++) bar(m, at(i / (float)nx, .12f), at(i / (float)nx, 1.42f), .009f, 3, A);
    }
    if (what != PI_SNOWMAN && what != PI_IGLOO && what != PI_PARK) wear(m, v[PI_WORN] * .6f, sd, V(.55f, .55f, .55f));
    landed(m, out, v[PI_SIZE], sd);
}
