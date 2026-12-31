// jugo_art.h - Jugo, 40 and something, from the Balkans. Drawn like a cartoon figure of a CD-ROM of 1996: round airbrushed shapes, a brush
// line around them, thicker on the side of the shadow. Everything is a shape with a distance (Blob: a closed curve, Limb: a bent tube), so
// he can be drawn at any size and any part can move. His own space is 420 x 560, y goes down, he stands on 545. L and R are as we see him.
#pragma once

namespace jugo {
struct C3 { float r, g, b; };
constexpr C3 rgb(u32 c) { return { (c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f }; }
static C3 mix(C3 a, C3 b, float k) { return { a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k }; }
typedef std::vector<Pt> Path;

// ------------------------------------------------------------------ shapes. at(): how far from the edge (inside is negative), and which way the surface looks
struct Hit { float d, nx, ny; };
struct Shape { float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; virtual Hit at(float x, float y) const = 0; virtual ~Shape() {} void grow(Pt p, float r) { x0 = std::min(x0, p.x - r); y0 = std::min(y0, p.y - r); x1 = std::max(x1, p.x + r); y1 = std::max(y1, p.y + r); } };
static Path curve(const Path& c, bool closed, int n = 8) {   // through all the points
    Path o; const int N = (int)c.size(), E = closed ? N : N - 1; auto P = [&](int i) { return closed ? c[(i + N) % N] : c[clampv(i, 0, N - 1)]; };
    for (int i = 0; i < E; i++) { const Pt a = P(i - 1), b = P(i), d = P(i + 1), e = P(i + 2); for (int k = 0; k < n; k++) { const float t = k / (float)n, t2 = t * t, t3 = t2 * t; auto f = [&](float p, float q, float r, float s) { return .5f * (2 * q + (r - p) * t + (2 * p - 5 * q + 4 * r - s) * t2 + (3 * q - p - 3 * r + s) * t3); }; o.push_back({ f(a.x, b.x, d.x, e.x), f(a.y, b.y, d.y, e.y) }); } } if (!closed) o.push_back(c.back()); return o;
}
static Path mirrored(Path half) {                           // half: from the middle at the top, over the right side, to the middle at the bottom
    const int n = (int)half.size(); for (int i = n - 2; i > 0; i--) half.push_back({ 420 - half[i].x, half[i].y }); return half;
}
struct Blob : Shape {
    Path p; float round;                                    // round: how far the edge bends
    Blob(const Path& c, float r, bool smoothed = true) : p(smoothed ? curve(c, true) : c), round(r) { for (auto& q : p) grow(q, 0); }
    Hit at(float x, float y) const override {
        float best = 1e9f, bx = 0, by = 0, bl = 1, wx = 0, wy = 0, ws = 0; bool in = false; const int n = (int)p.size();
        for (int i = 0; i < n; i++) {
            const Pt a = p[i], b = p[(i + 1) % n]; const float ex = b.x - a.x, ey = b.y - a.y, l2 = ex * ex + ey * ey + 1e-6f, k = sat(((x - a.x) * ex + (y - a.y) * ey) / l2), dx = a.x + ex * k - x, dy = a.y + ey * k - y, d2 = dx * dx + dy * dy + .01f; if (d2 < best) best = d2, bx = ey, by = -ex, bl = sqrtf(l2) * (bx * dx + by * dy < 0 ? -1.f : 1.f);
            const float soft = d2 + 9, w = sqrtf(l2) / (soft * soft); wx += dx * w; wy += dy * w; ws += w * sqrtf(d2); if ((a.y > y) != (b.y > y) && x < a.x + ex * (y - a.y) / (b.y - a.y)) in = !in;
        }
        const float d = sqrtf(best); if (!in) return { d, 0, 0 }; const float t = sat(d / round), tilt = (1 - t) * (1 - t) * .55f + (1 - t) * .45f, k = sat(1 - d / 14); return { -d, (wx / ws * (1 - k) + bx / bl * k) * tilt, (wy / ws * (1 - k) + by / bl * k) * tilt };      // at the edge: straight out; further in: away from all edges
    }
};
static Path oval(float cx, float cy, float rx, float ry, float turn = 0) { Path o; for (int i = 0; i < 40; i++) { const float a = i * TAU / 40, u = cosf(a) * rx, v = sinf(a) * ry; o.push_back({ cx + u * cosf(turn) - v * sinf(turn), cy + u * sinf(turn) + v * cosf(turn) }); } return o; }
struct Oval : Shape {                                       // a ball that is pressed flat
    float cx, cy, rx, ry, c, s; Oval(float x, float y, float a, float b, float turn = 0) : cx(x), cy(y), rx(a), ry(b), c(cosf(turn)), s(sinf(turn)) { for (auto& q : oval(x, y, a, b, turn)) grow(q, 1); }
    Hit at(float x, float y) const override { const float u = ((x - cx) * c + (y - cy) * s) / rx, v = (-(x - cx) * s + (y - cy) * c) / ry, k = sqrtf(u * u + v * v) + 1e-5f, g = sqrtf(u * u / (rx * rx) + v * v / (ry * ry)) + 1e-6f; return { k * (k - 1) / g, u * c - v * s, u * s + v * c }; }
};
struct Limb : Shape {
    Path p; std::vector<float> r;
    Limb(const Path& c, const std::vector<float>& rad, int n = 7) : p(curve(c, false, n)) { const int m = (int)p.size(); for (int i = 0; i < m; i++) { const float q = i / (float)(m - 1) * (rad.size() - 1); const int k = std::min((int)q, (int)rad.size() - 2); r.push_back(rad[k] + (rad[k + 1] - rad[k]) * (q - k)); grow(p[i], r.back()); } }
    Hit at(float x, float y) const override {
        Hit h = { 1e9f, 0, 0 }; for (size_t i = 0; i + 1 < p.size(); i++) { const Pt a = p[i], b = p[i + 1]; const float ex = b.x - a.x, ey = b.y - a.y, k = sat(((x - a.x) * ex + (y - a.y) * ey) / (ex * ex + ey * ey + 1e-6f)), dx = x - a.x - ex * k, dy = y - a.y - ey * k, R = r[i] + (r[i + 1] - r[i]) * k, l = sqrtf(dx * dx + dy * dy); if (l - R < h.d) h = { l - R, dx / (R + .01f), dy / (R + .01f) }; } return h;
    }
};

// ------------------------------------------------------------------ the brush
struct Dye { C3 dark, mid, light, shine; float gloss; int feel = 0; };      // gloss: 0 cloth, 1 wet. feel: what it is made of, only in the DOS games
enum { SMOOTH_, FUR_, GRAINX_, GRAINY_, CLOTH_, ROUGH_ };
static float feelOf(int t, float x, float y) { switch (t) { case FUR_: return (bNoise(x * .50f + y * .10f, y * .13f, 71) - .5f) * .55f; case GRAINX_: return (bNoise(x * .04f, y * .55f, 72) - .5f) * .8f; case GRAINY_: return (bNoise(x * .55f, y * .04f, 72) - .5f) * .8f; case CLOTH_: return (bNoise(x * .10f + y * .05f, y * .045f, 74) - .5f) * .42f; case ROUGH_: return (bNoise(x * .30f, y * .30f, 75) - .5f) * .40f; default: return 0; } }
static const Dye SKIN = { rgb(0x9C4A32), rgb(0xE59A6E), rgb(0xFFCFA0), rgb(0xFFF0D8), .45f }, NOSE = { rgb(0x9C3428), rgb(0xE87A5C), rgb(0xFFB08C), rgb(0xFFF4E8), .95f }, SHIRT = { rgb(0x8088A8), rgb(0xDCE0E8), rgb(0xFFFFFF), rgb(0xFFFFFF), 0 }, PANTS = { rgb(0x101C50), rgb(0x2C489C), rgb(0x5478D0), rgb(0x88A8F0), .15f },
    HAIR = { rgb(0x080608), rgb(0x241A1C), rgb(0x54444C), rgb(0x9890B0), .5f }, WHITE = { rgb(0xA8B0C8), rgb(0xF0F2F6), rgb(0xFFFFFF), rgb(0xFFFFFF), .2f }, GOLD = { rgb(0x7C4408), rgb(0xE0A020), rgb(0xFFE468), rgb(0xFFFFE8), 1 }, GLASS = { rgb(0x2C1006), rgb(0x7C3C10), rgb(0xC87428), rgb(0xFFF0C0), 1 }, RUBBER = { rgb(0x601010), rgb(0xC02820), rgb(0xF06048), rgb(0xFFC0A8), .4f }, BLACK = { rgb(0x080608), rgb(0x100C10), rgb(0x282028), rgb(0xFFFFFF), 0 }, LABEL = { rgb(0xB88820), rgb(0xF4D454), rgb(0xFFF0A0), rgb(0xFFFFFF), 0 }, MOUTH = { rgb(0x280408), rgb(0x501018), rgb(0x701820), rgb(0x903030), 0 }, TONGUE = { rgb(0x902838), rgb(0xD85868), rgb(0xF08890), rgb(0xFFD0D0), .6f }, CIG = { rgb(0xA06820), rgb(0xE09848), rgb(0xF8C078), rgb(0xFFE8C0), 0 };
static const C3 INK = rgb(0x1C0E10);
struct Canvas {
    int w, h; float s, ox, oy, sn = 0; std::vector<C3> c; std::vector<float> a;       // s: dots per unit
    Canvas(int W, int H, float S, float X = 0, float Y = 0) : w(W), h(H), s(S), ox(X), oy(Y), c((size_t)W * H, C3{ 0, 0, 0 }), a((size_t)W * H, 0.f) {}
    // dos: as an artist did it in 1996. A dot is there or not, a color has a few steps with a checkerboard between them
    bool dos = false;
    static float bayer(int x, int y) { static const float B[] = { .125f, .625f, .875f, .375f }; return B[(y & 1) * 2 + (x & 1)]; }
    void over(size_t i, C3 q, float k) { if (k <= 0) return; if (dos) { if (k >= .5f) c[i] = q, a[i] = 1; return; } const float o = k + a[i] * (1 - k); c[i] = mix(c[i], q, k / o); a[i] = o; }
    template <class F> void each(const Shape& S, float pad, F f) { const int X0 = std::max(0, (int)((S.x0 - pad - ox) * s) - 1), X1 = std::min(w - 1, (int)((S.x1 + pad - ox) * s) + 1), Y0 = std::max(0, (int)((S.y0 - pad - oy) * s) - 1), Y1 = std::min(h - 1, (int)((S.y1 + pad - oy) * s) + 1); for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) { const float u = (x + .5f) / s + ox, v = (y + .5f) / s + oy; f((size_t)y * w + x, u, v, S.at(u, v)); } }
    float cover(float d) const { return sat(.5f - d * s); }
    static C3 shade(const Dye& q, float nx, float ny) {     // light from the upper left, a little of it comes back from below on the right
        const float m = std::min(1.f, sqrtf(nx * nx + ny * ny)), nz = sqrtf(std::max(0.f, 1 - m * m)), l = -.48f * nx - .62f * ny + .62f * nz, back = sat((.62f * nx + .45f * ny) * 1.6f - .75f) * .35f, v = sat(.34f + .66f * l);
        auto ease = [](float k) { k = sat(k); return k * k * (3 - 2 * k); }; C3 o = v < .55f ? mix(q.dark, q.mid, ease(v / .55f)) : mix(q.mid, q.light, ease((v - .55f) / .40f)); o = mix(o, q.mid, back); return mix(o, q.shine, q.gloss * ease((l - .90f) / .085f));
    }
    static C3 steps(const Dye& q, float nx, float ny, int x, int y, float grain = 0) {      // five steps and a gleam
        const float m = std::min(1.f, sqrtf(nx * nx + ny * ny)), nz = sqrtf(std::max(0.f, 1 - m * m)), l = -.50f * nx - .62f * ny + .60f * nz, back = sat((.62f * nx + .45f * ny) * 1.6f - .85f) * .30f; if (q.gloss > .3f && l > .955f) return q.shine;
        const int i = bb::tone(.30f + .72f * l + back + grain, 5, x, y, .46f); C3 o = i == 0 ? mix(q.dark, INK, .30f) : i < 2 ? mix(q.dark, q.mid, .5f) : mix(q.mid, q.light, (i - 2) * .5f); const float g = o.r * .3f + o.g * .55f + o.b * .15f; auto f = [&](float a) { return sat(g + (a - g) * 1.42f); }; return { f(o.r), f(o.g), f(o.b) };
    }
    void fill(const Shape& S, const Dye& q, const Shape* clip = nullptr, float k = 1) { each(S, 1, [&](size_t i, float x, float y, const Hit& t) { float m = cover(t.d) * (dos ? 1 : k); if (m <= 0) return; if (clip) m = dos ? std::min(m, cover(clip->at(x, y).d)) : m * cover(clip->at(x, y).d); over(i, dos ? steps(q, t.nx, t.ny, (int)(i % w), (int)(i / w), q.feel ? feelOf(q.feel, x, y) * clampv(s * 2.f, .4f, 1.f) : 0) : shade(q, t.nx, t.ny), m); }); }
    void line(const Shape& S, float t = 2.6f, C3 col = INK) { each(S, t * 2, [&](size_t i, float x, float y, const Hit& q) { if (q.d > t * 1.6f) return; const float e = 1.5f; const float side = 1.1f + .28f * clampv((q.d - S.at(x - e, y - e).d) / (e * 1.414f), -1.f, 1.f); over(i, col, cover(q.d - std::max(t * side, .75f / s))); }); }
    void edge(const Shape& S, const Shape& clip, float t) { each(S, t, [&](size_t i, float x, float y, const Hit& q) { over(i, INK, cover(fabsf(q.d) - t) * cover(clip.at(x, y).d)); }); }
    void put(const Shape& S, const Dye& q, float t = 2.6f) { line(S, dos ? std::min(t, 1.5f / s) : t); fill(S, q); }      // dos: one dot of black, however near it comes
    void group(std::initializer_list<const Shape*> all, const Dye& q, float t = 2.6f) { for (auto* S : all) line(*S, t); for (auto* S : all) fill(*S, q); }      // one thing made of many: no lines between them
    void hair(const Path& p, float r0, float r1, C3 col = INK) { const float least = .42f / s, faint = std::min(1.f, r0 * s / .32f); const Limb l(p, { std::max(r0, least), std::max(r0 * .8f, least), std::max(r1, least * .5f) }, 5); each(l, 1, [&](size_t i, float, float, const Hit& t) { over(i, col, cover(t.d) * faint); }); }
    void air(float cx, float cy, float rx, float ry, C3 col, float k, const Shape& clip) { const Oval o(cx, cy, rx, ry); each(o, 1, [&](size_t i, float x, float y, const Hit&) { const float u = (x - cx) / rx, v = (y - cy) / ry, e = sat(1 - u * u - v * v); if (dos) { if (a[i] <= 0 || clip.at(x, y).d > 0) return; const float n = floorf(k * e * e * (3 - 2 * e) * 4 + bayer((int)(i % w), (int)(i / w))) / 4; if (n > 0) c[i] = mix(c[i], col, n); return; } over(i, col, k * e * e * (3 - 2 * e) * cover(clip.at(x, y).d + 1)); }); }      // the airbrush
};

// ------------------------------------------------------------------ what he does
struct Look { float lid = .30f, brow = 0, lift = 0, px = 0, py = 0, pupil = 10, open = .35f, smile = 1, blush = .25f; bool clench = false, shut = false; };      // brow: over 0 is angry
struct Pose { Look face; Pt elbow = { 366, 356 }, hand = { 366, 292 }; float bottle = 0; bool drink = false; float sway = 0; };
static const Look GRIN, SHOUT = { .16f, 1, 4, 0, 0, 7.5f, 1, -.6f, .85f }, DRUNK = { .62f, -.7f, -5, 3, 5, 10, .28f, .8f, 1 }, SHOCK = { 0, -1, -15, 0, 0, 5, .8f, -.3f, .05f }, SULK = { .45f, .45f, 3, -10, 3, 9.5f, 0, -1, .3f }, GULP = { .30f, -.5f, -8, 9, 5, 9, .12f, 0, .8f };

static void curls(Canvas& c, const float (*q)[3], int n, bool flip) {      // the hair on the sides: round locks, each one with a turn of light in it
    auto X = [&](float x) { return flip ? 420 - x : x; }; for (int i = 0; i < n; i++) c.line(Oval(X(q[i][0]), q[i][1], q[i][2], q[i][2] * .93f), 2); const Dye flat = { rgb(0x100A0C), rgb(0x1A1214), rgb(0x2C2226), rgb(0x2C2226), 0 }; for (int i = 0; i < n; i++) c.fill(Oval(X(q[i][0]), q[i][1], q[i][2], q[i][2] * .93f), flat);
    Rng g(flip ? 5 : 6); for (int i = 0; i < n * 5; i++) { const float* o = q[i % n]; const float a0 = g.r(0, TAU), m = o[2] * g.r(.2f, .95f), x = X(o[0]) + cosf(a0) * m, y = o[1] + sinf(a0) * m, r = g.r(3.5f, 6.5f), dir = g.ch(.5f) ? 1.f : -1.f, s0 = g.r(0, TAU); Path p; for (int k = 0; k < 8; k++) { const float a = s0 + dir * k * .8f, e = r * (1 - k * .10f); p.push_back({ x + cosf(a) * e, y + sinf(a) * e }); } c.hair(p, 1.7f, 1, rgb(0x0A0608)); for (auto& w : p) w.x -= .7f, w.y -= .8f; if (i % 5 < 3) c.hair({ p[1], p[2], p[3], p[4] }, .85f, .4f, rgb(i & 1 ? 0x8C7C88 : 0x5C4C58)); }
}
static void fur(Canvas& c, const Limb& l, int n, float len, u32 seed, float down = .8f) {      // on arms and hands: it lies along them, and a little sticks out
    Rng g(seed); const int m = (int)l.p.size(); for (int i = 0; i < n; i++) { const int k = 1 + g.i(m - 2); const float u = g.r(-1, 1), dx = l.p[k].x - l.p[k - 1].x, dy = l.p[k].y - l.p[k - 1].y, q = 1 / (hypotf(dx, dy) + .001f), tx = dx * q, ty = dy * q, nx = -ty, ny = tx, x = l.p[k].x + nx * u * l.r[k], y = l.p[k].y + ny * u * l.r[k], L = len * g.r(.7f, 1.2f), ax = tx * down + nx * u * .75f, ay = ty * down + ny * u * .75f; c.hair({ { x, y }, { x + ax * L * .5f, y + ay * L * .5f + .6f }, { x + ax * L, y + ay * L + 2 } }, .75f, .25f, rgb(0x2C1A18)); }
}

static void foot(Canvas& c, bool flip) {                    // white tennis socks in rubber slides, always
    auto X = [&](float x) { return flip ? 420 - x : x; }; const Limb sole({ { X(178), 536 }, { X(130), 538 }, { X(74), 537 } }, { 8, 9, 8 }), sock({ { X(160), 486 }, { X(156), 512 }, { X(120), 520 }, { X(88), 521 } }, { 19, 19, 17, 17 }); c.put(sole, RUBBER); c.put(sock, WHITE);
    for (int k = 0; k < 3; k++) c.hair({ { X(75.f + k * 9), 515.f + k * 2 }, { X(77.f + k * 9), 521 }, { X(75.f + k * 9), 526 } }, .8f, .3f, rgb(0x9098B0));
    for (int k = 0; k < 2; k++) { const Limb ring({ { X(140), 494.f + k * 7 }, { X(158), 498.f + k * 7 }, { X(177), 494.f + k * 7 } }, { 1.7f, 1.7f, 1.7f }); c.fill(ring, k ? RUBBER : PANTS, &sock); }
    const Blob strap({ { X(136), 498 }, { X(121), 499 }, { X(104), 503 }, { X(100), 520 }, { X(98), 539 }, { X(120), 541 }, { X(140), 540 }, { X(142), 518 } }, 13); c.put(strap, RUBBER); for (int k = 0; k < 2; k++) { const Limb s({ { X(113.f + k * 10), 498 }, { X(110.f + k * 11), 518 }, { X(108.f + k * 12), 545 } }, { 2.4f, 2.4f, 2.4f }); c.fill(s, WHITE, &strap); }
}
static void legs(Canvas& c) {
    const Limb a({ { 172, 436 }, { 160, 468 }, { 156, 500 } }, { 40, 34, 27 }), b({ { 248, 436 }, { 260, 468 }, { 264, 500 } }, { 40, 34, 27 }); const Oval hips(210, 440, 82, 34); c.group({ &a, &b, &hips }, PANTS, 3);
    for (int f = 0; f < 2; f++) { auto X = [&](float x) { return f ? 420 - x : x; }; for (int k = 0; k < 2; k++) c.fill(Limb({ { X(136.f + k * 9), 430 }, { X(131.f + k * 8), 468 }, { X(134.f + k * 7), 530 } }, { 2.6f, 2.6f, 2.2f }), WHITE, f ? (const Shape*)&b : &a); c.hair({ { X(196), 462 }, { X(187), 470 }, { X(172), 474 } }, 1.4f, .3f, rgb(0x101840)); c.hair({ { X(184), 508 }, { X(168), 513 }, { X(150), 511 } }, 1.2f, .3f, rgb(0x101840)); c.hair({ { X(182), 494 }, { X(170), 500 }, { X(158), 500 } }, 1.2f, .3f, rgb(0x101840)); }
}
static void trunk(Canvas& c) {
    const Blob body(mirrored({ { 210, 258 }, { 254, 264 }, { 292, 280 }, { 310, 312 }, { 332, 350 }, { 349, 394 }, { 336, 440 }, { 284, 470 }, { 210, 479 } }), 104); c.put(body, SKIN, 3);
    c.air(210, 484, 120, 26, rgb(0x7C3424), .5f, body); const Oval navel(210, 453, 8, 5.5f); c.fill(navel, { rgb(0x4C1810), rgb(0x6C2818), rgb(0x9C4A32), rgb(0x9C4A32), 0 }); c.hair({ { 199, 448 }, { 210, 444 }, { 222, 448 } }, 1.6f, .5f); Rng g(4);
    for (int i = 0; i < 40; i++) { const float x = 210 + g.r(-1, 1) * g.r(4, 66), y = g.r(438, 468) - fabsf(x - 210) * .12f; if (hypotf(x - 210, (y - 452) * 1.4f) < 11) continue; c.hair({ { x, y }, { x + (x < 210 ? 2.f : -2.f), y + 3 }, { x + (x < 210 ? 3.f : -3.f), y + 8 } }, .8f, .25f, rgb(0x2C1A18)); }
    // the undershirt. It was his size once
    const Blob shirt(mirrored({ { 210, 326 }, { 234, 318 }, { 249, 294 }, { 254, 262 }, { 276, 268 }, { 279, 300 }, { 294, 324 }, { 325, 338 }, { 343, 374 }, { 346, 402 }, { 334, 415 }, { 272, 429 }, { 210, 432 } }), 96); c.air(210, 436, 134, 22, rgb(0x5C2418), .5f, body); c.put(shirt, SHIRT, 2.6f);
    c.air(300, 400, 60, 70, rgb(0x7880A8), .45f, shirt); c.air(172, 352, 48, 34, rgb(0xFFFFFF), .8f, shirt);
    for (int f = 0; f < 2; f++) { auto X = [&](float x) { return f ? 420 - x : x; }; c.hair({ { X(110), 334 }, { X(134), 343 }, { X(158), 342 } }, 1.5f, .3f, rgb(0x7078A0)); c.hair({ { X(94), 352 }, { X(114), 362 }, { X(133), 364 } }, 1.3f, .3f, rgb(0x7078A0)); c.hair({ { X(82), 398 }, { X(106), 402 }, { X(126), 411 } }, 1.3f, .3f, rgb(0x7078A0)); }
    c.hair({ { 90, 408 }, { 150, 421 }, { 210, 425 }, { 270, 421 }, { 330, 408 } }, .9f, .8f, rgb(0x9098B8)); const Blob stain({ { 232, 356 }, { 241, 352 }, { 249, 358 }, { 246, 367 }, { 249, 379 }, { 243, 383 }, { 240, 371 }, { 231, 367 } }, 6); c.fill(stain, { rgb(0xB03C10), rgb(0xD85C20), rgb(0xF08840), rgb(0xFFFFFF), .3f }, nullptr, .85f); c.fill(Oval(256, 350, 3, 2.5f), { rgb(0xB03C10), rgb(0xD85C20), rgb(0xF08840), rgb(0xFFFFFF), 0 }, nullptr, .8f);      // ajvar
    for (int i = 0; i < 88; i++) { const float u = g.r(-1, 1), y = g.r(288, 332), x = 210 + u * (y < 316 ? 32 : 24), k = u * 5; if (y > 326 && fabsf(u) > .8f) continue; const float b = g.r(4, 9); c.hair({ { x, y }, { x + k * .4f + g.r(-3, 3), y + b * .5f }, { x + k + g.r(-4, 4), y + b } }, .95f, .3f, rgb(g.ch(.3f) ? 0x4C3430 : 0x20100F)); }
    for (int f = 0; f < 2; f++) for (int i = 0; i < 15; i++) { const float u = i / 14.f, x = 278 + u * 21, y = 272 + u * u * 20; c.hair({ { f ? 420 - x : x, y + 2 }, { (f ? 420 - x - 2 : x + 2), y - 3 }, { (f ? 420 - x - 5 - u * 4 : x + 5 + u * 4), y - 6 - (i % 3) } }, .9f, .25f); }      // shoulders too
    const Path N = { { 163, 270 }, { 176, 296 }, { 210, 313 }, { 244, 296 }, { 257, 270 } }; c.put(Limb(N, { 2.7f, 2.7f }), GOLD, 1.4f); const Path B = curve(N, false, 9); for (size_t i = 1; i < B.size(); i += 2) c.hair({ { B[i].x - 1.5f, B[i].y - 1.5f }, { B[i].x, B[i].y }, { B[i].x + 1.5f, B[i].y + 1.5f } }, .6f, .5f, rgb(0x7C4408));
    const Oval ring(210, 325, 9, 8.5f); c.put(ring, GOLD, 1.6f); c.fill(Oval(210, 326.5f, 4.6f, 3.8f), { rgb(0x40200C), rgb(0x502818), rgb(0x603020), rgb(0x603020), 0 }); c.fill(Limb({ { 206, 322 }, { 210, 323.5f }, { 214, 322 } }, { 1.5f, 1.5f }), GOLD);      // the pendant opens bottles
}

// a hand around the bottle. u to the right, v along the bottle, both turned with it
static int tiny(Canvas& p, int x, int y, const char* s, u32 c);      // jugo_dos.h
static void bottle(Canvas& c, Pt at, float turn, const Limb* arm) {
    const float ct = cosf(turn), st = sinf(turn); auto P = [&](float u, float v) { return Pt{ at.x + u * ct - v * st, at.y + u * st + v * ct }; }; auto path = [&](Path p) { for (auto& q : p) q = P(q.x, q.y); return p; };
    const Limb thumb(path({ { 18, -8 }, { 2, -22 }, { -20, -27 } }), { 9, 8.5f, 7.5f }); c.put(thumb, SKIN, 2.2f); const Pt n = P(-21.5f, -28.5f); c.fill(Oval(n.x, n.y, 4.4f, 3.3f, turn + .3f), { rgb(0xD88C68), rgb(0xFFD0B0), rgb(0xFFE8D0), rgb(0xFFFFFF), .3f });
    const Pt m = P(22, 1); const Oval palm(m.x, m.y, 15, 25, turn); if (arm) { c.group({ arm, &palm }, SKIN, 2.8f); fur(c, *arm, 80, 10, 12); } else c.put(palm, SKIN);
    const Blob glass(path({ { -6.5f, -84 }, { 6.5f, -84 }, { 6.5f, -58 }, { 10, -42 }, { 17, -30 }, { 18, -16 }, { 18, 50 }, { 15, 56 }, { -15, 56 }, { -18, 50 }, { -18, -16 }, { -17, -30 }, { -10, -42 }, { -6.5f, -58 } }), 15); c.put(glass, GLASS, 2.6f); c.fill(Limb(path({ { -11, -20 }, { -12, 10 }, { -11, 46 } }), { 1.6f, 2.2f, 1.2f }), { rgb(0xF0C080), rgb(0xFFE0A8), rgb(0xFFF8E0), rgb(0xFFFFFF), 1 }, nullptr, .75f); c.put(Limb(path({ { -6, -81 }, { 6, -81 } }), { 3.4f, 3.4f }), GLASS, 1.8f);
    const Blob label(path({ { -17.5f, 27 }, { 0, 28.5f }, { 17.5f, 27 }, { 17.5f, 38 }, { 17.5f, 49 }, { 0, 50.5f }, { -17.5f, 49 }, { -17.5f, 38 } }), 9, false); c.fill(label, LABEL); auto ink = [&](Path p) { c.hair(path(p), 1.15f, 1.1f, rgb(0xA01818)); };      // PIVO
    const bool dots = c.dos && fabsf(turn) < .3f; if (dots) { const Pt o = P(0, 38.5f); tiny(c, (int)((o.x - c.ox) * c.s) - 6, (int)((o.y - c.oy) * c.s) - 2, "PIVO", 0xA01818); }
    if (!dots) ink({ { -13, 45 }, { -13, 33 } }), ink({ { -13, 33 }, { -7.5f, 35.5f }, { -13, 39 } }), ink({ { -4, 33 }, { -4, 45 } }), ink({ { -1, 33 }, { 2, 45 } }), ink({ { 2, 45 }, { 5, 33 } }), ink({ { 11, 33 }, { 8, 36 }, { 8, 42 }, { 11, 45 }, { 14, 42 }, { 14, 36 }, { 11, 33 } });
    const float V[] = { 19, 7, -5.5f, -17 }, E[] = { -13, -17, -18, -16 }; for (int i = 0; i < 4; i++) c.put(Limb(path({ { 25, V[i] - 1 }, { 6, V[i] - 2 }, { E[i], V[i] + 1 } }), { 8.2f, 8, 7 }), SKIN, 2);
    for (int i = 0; i < 4; i++) { const Pt q = P(25, V[i]); c.fill(Oval(q.x + 2 * ct, q.y + 2 * st, 7, 6.4f), SKIN); for (int k = 0; k < 4; k++) c.hair(path({ { 13.f + k * 3, V[i] - 4 + k % 2 * 3 }, { 10.f + k * 3, V[i] - 2 + k % 2 * 3 }, { 7.f + k * 3, V[i] + k % 2 * 3 } }), .6f, .2f, rgb(0x2C1A18)); }
}
static void leftArm(Canvas& c) {                            // the hand that lies on the belly
    const Limb arm({ { 122, 296 }, { 78, 328 }, { 54, 366 }, { 82, 397 }, { 128, 401 } }, { 24, 23, 21, 17, 15 }); c.put(arm, SKIN, 3);
    const Limb thumb({ { 118, 386 }, { 134, 370 }, { 150, 361 } }, { 9, 8.5f, 7.5f }); c.put(thumb, SKIN, 2.2f); c.fill(Oval(152, 359.5f, 4.6f, 3.4f, -.5f), { rgb(0xD88C68), rgb(0xFFD0B0), rgb(0xFFE8D0), rgb(0xFFFFFF), .3f });
    static const float Y[] = { 420, 411, 401, 390 }, X[] = { 160, 172, 176, 171 }; for (int i = 0; i < 4; i++) { const float y = Y[i], x = X[i]; c.put(Limb({ { 126, y * .55f + 398 * .45f }, { 148, y - 3 }, { x, y } }, { 8.2f, 8.4f, 7 }), SKIN, 2); c.fill(Oval(x + 1.5f, y - .6f, 4.2f, 3.4f), { rgb(0xD88C68), rgb(0xFFD0B0), rgb(0xFFE8D0), rgb(0xFFFFFF), .3f }); }
    c.fill(arm, SKIN); fur(c, arm, 90, 10, 11); for (int i = 0; i < 4; i++) c.hair({ { 131, 388.f + i * 7 }, { 135, 389.f + i * 7.5f }, { 138, 389.f + i * 8.5f } }, 1.1f, .4f, rgb(0x9C4A32)); Rng g(8); for (int i = 0; i < 22; i++) { const float x = g.r(108, 148), y = g.r(386, 410); c.hair({ { x, y }, { x + 3, y + 1 }, { x + 7, y + 3 } }, .7f, .2f, rgb(0x2C1A18)); }
}
static Limb rightArm(const Pose& p) { return Limb({ { 298, 296 }, { (298 + p.elbow.x) / 2 + 7, (296 + p.elbow.y) / 2 - 5 }, p.elbow, { (p.hand.x + p.elbow.x) / 2 + 8, (p.hand.y + p.elbow.y) / 2 + 2 }, { p.hand.x + 22 * cosf(p.bottle), p.hand.y + 14 * cosf(p.bottle) + 22 * sinf(p.bottle) } }, { 24, 23, 21, 18, 15 }); }

static void cigarette(Canvas& c, bool back) {               // one for later. It stands between his head and his right ear, so what hides it has to be painted after it
    auto P = [&](float x, float y) { return Pt{ back ? 420 - x : x, y }; }; c.put(Limb({ P(116, 164), P(86, 64) }, { 5.6f, 5.6f }), WHITE, 2); c.fill(Limb({ P(90.8f, 80), P(86, 64) }, { 5.6f, 5.6f }), CIG);
}
static void head(Canvas& c, const Look& f, bool ends = true) {
    // everything behind the face
    static const float LOCK[][3] = { { 306, 82, 13 }, { 318, 98, 15 }, { 303, 104, 15 }, { 325, 118, 13 }, { 309, 126, 14 }, { 297, 74, 10 }, { 320, 206, 11 }, { 311, 196, 11 } };
    if (ends) { const Oval chin(210, 266, 74, 26); c.put(chin, SKIN, 2.6f); c.air(210, 262, 84, 22, rgb(0x7C3424), .6f, chin); }
    for (int k = 0; k < 2; k++) {
        auto X = [&](float x) { return k ? 420 - x : x; }; curls(c, LOCK, 8, k == 1); if (k) cigarette(c, false); const Blob ear({ { X(294), 142 }, { X(318), 116 }, { X(346), 102 }, { X(361), 112 }, { X(355), 146 }, { X(334), 180 }, { X(312), 194 }, { X(294), 192 } }, 17); c.put(ear, SKIN, 3);
        const Blob hole({ { X(305), 152 }, { X(326), 130 }, { X(345), 119 }, { X(343), 140 }, { X(326), 166 }, { X(308), 176 } }, 10); c.fill(hole, { rgb(0x702818), rgb(0xA84C38), rgb(0xD07C5C), rgb(0xE09070), 0 }); for (int i = 0; i < 9; i++) c.hair({ { X(306.f + i), 158.f + i * 1.5f }, { X(314.f + i), 154.f + i * 2.4f }, { X(321.f + i % 4 * 3), 153.f + i * 4 } }, 1.1f, .3f);
    }
    const Blob skull(mirrored({ { 210, 46 }, { 254, 54 }, { 288, 88 }, { 298, 130 }, { 306, 176 }, { 311, 214 }, { 296, 250 }, { 256, 274 }, { 210, 280 } }), 74); c.put(skull, SKIN, 3);
    // three days without a razor
    c.air(210, 262, 122, 70, rgb(0x50505C), .72f, skull); c.air(118, 216, 40, 60, rgb(0x50505C), .38f, skull); c.air(302, 216, 40, 60, rgb(0x50505C), .42f, skull); Rng g(21); for (int i = 0; i < 150; i++) { const float x = g.r(110, 310), y = g.r(206, 277); if (fabsf(x - 210) > 104 - (y - 206) * .55f || (fabsf(x - 210) < 74 && y < 246)) continue; c.hair({ { x, y }, { x + .5f, y + 1.5f }, { x + (x - 210) * .015f, y + 3.5f } }, .7f, .4f, rgb(0x302830)); }
    c.air(150, 200, 38, 26, rgb(0xE03828), f.blush * .8f, skull); c.air(270, 200, 38, 26, rgb(0xE03828), f.blush * .8f, skull); c.air(174, 78, 44, 25, rgb(0xFFF4E0), .75f, skull);
    c.hair({ { 174, 92 }, { 206, 88 - f.lift * .3f }, { 244, 93 } }, 1.2f, .3f, rgb(0xB0603C)); c.hair({ { 184, 82 }, { 210, 79 - f.lift * .3f }, { 236, 83 } }, 1, .3f, rgb(0xB0603C));
    // what is left of his hair goes over the top, and three of them do not want to
    for (int i = 0; i < 7; i++) { const float u = i * 4.4f; c.hair({ { 296 - i * 1.4f, 92 - i * 4.6f }, { 262 - u * .3f, 55 - i * .6f + u * .22f }, { 208 - u * .5f, 44 + i * 3.1f }, { 158 - u * .2f, 55 + i * 3.6f }, { 128, 84 + i * 2.4f } }, 1.8f, 1.1f, rgb(i & 1 ? 0x302024 : 0x120A0C)); }
    c.hair({ { 204, 47 }, { 196, 30 }, { 184, 22 }, { 176, 27 } }, 2.3f, .6f); c.hair({ { 211, 46 }, { 212, 26 }, { 204, 11 }, { 194, 9 } }, 2.4f, .6f); c.hair({ { 218, 47 }, { 229, 32 }, { 243, 30 }, { 247, 38 } }, 2.3f, .6f);
    // the mouth, most of it is under the mustache
    const float o = f.open * 34, s = f.smile * 13, wide = 47 - f.open * (f.smile < 0 ? 12 : 0); const Blob mouth({ { 210 - wide, 240 - s * .7f }, { 186, 241 + s * .25f }, { 210, 242 + s * .4f }, { 234, 241 + s * .25f }, { 210 + wide, 240 - s * .7f }, { 210 + wide * .66f, 243 + s * .5f + o * .75f }, { 210, 244 + s * .8f + o }, { 210 - wide * .66f, 243 + s * .5f + o * .75f } }, 9); c.put(mouth, MOUTH, 2.4f);
    if (f.open > .1f) {
        c.fill(Oval(210, 252 + s * .7f + o, 25, 6 + o * .28f), TONGUE, &mouth); static const float TX[] = { 171, 184, 197.5f, 224, 237, 249 }; for (int i = 0; i < 6; i++) { const Blob t({ { TX[i] - 6, 232 }, { TX[i] + 6, 232 }, { TX[i] + 6, 249 + s * .3f }, { TX[i] + 3, 252 + s * .35f }, { TX[i] - 4, 252 + s * .35f }, { TX[i] - 6, 248 + s * .3f } }, 5, false); c.fill(t, i == 4 ? GOLD : Dye{ rgb(0xA89058), rgb(0xF4E4B0), rgb(0xFFF8E0), rgb(0xFFFFFF), .4f }, &mouth); c.hair({ { TX[i] + 6.4f, 236 }, { TX[i] + 6.4f, 243 }, { TX[i] + 6.2f, 250 + s * .3f } }, .8f, .6f); } }      // the one in the middle went at a wedding
    c.hair({ { 190, 252 + s * .8f + o }, { 210, 255.5f + s * .8f + o }, { 231, 252 + s * .8f + o } }, 1.4f, .3f, rgb(0x7C3C30));
    // eyes that touch each other, tired lids, bags
    for (int k = 0; k < 2; k++) { const float x = k ? 240.f : 180.f, m = k ? -1.f : 1.f; c.air(x - m * 3, 178, 36, 17, rgb(0x8C3C48), .75f, skull); c.hair({ { x - m * 27, 169 }, { x - m * 9, 182 }, { x + m * 14, 179 } }, 1.7f, .5f, rgb(0x8C4030)); c.hair({ { x - m * 20, 180 }, { x - m * 6, 188 }, { x + m * 8, 186 } }, 1.2f, .3f, rgb(0xA85840)); }
    const Oval el(180, 142, 29, 34, .06f), er(240, 142, 29, 34, -.06f); c.line(el, 2.6f); c.line(er, 2.6f); for (int k = 0; k < 2; k++) {
        const Oval& e = k ? er : el; const float m = k ? -1.f : 1.f; if (k) c.line(e, 2.2f); c.fill(e, WHITE); for (int i = 0; i < 3; i++) c.hair({ { e.cx - m * 25, 150.f + i * 7 - 6 }, { e.cx - m * 19, 151.f + i * 6 - 5 }, { e.cx - m * 14, 149.f + i * 7 - 6 } }, .65f, .3f, rgb(0xD84848));
        const float px = e.cx + m * 9 + f.px, py = 150 + f.py; c.fill(Oval(px, py, f.pupil, f.pupil * 1.18f), BLACK, &e); c.fill(Oval(px - f.pupil * .35f, py - f.pupil * .45f, f.pupil * .34f, f.pupil * .38f), { rgb(0xFFFFFF), rgb(0xFFFFFF), rgb(0xFFFFFF), rgb(0xFFFFFF), 0 }, &e);
        const float lid = f.shut ? 1.02f : f.lid; if (lid > .02f) { const float y = 108 + 68 * lid, t = f.brow * 7 * m; const Blob l({ { e.cx - 40, 96 }, { e.cx + 40, 96 }, { e.cx + 40, y + t - 2 }, { e.cx + 14, y + t * .4f + 3 }, { e.cx - 14, y - t * .4f + 3 }, { e.cx - 40, y - t - 2 } }, 26); c.fill(l, SKIN, &e); c.edge(l, e, 1.5f); }
    }
    // one eyebrow is enough for both
    const float b = f.brow, l = f.lift; const Limb brow({ { 138, 112 + l - b * 9 }, { 160, 100 + l - b * 5 }, { 186, 100 + l + b * 5 }, { 210, 107 + l * .6f + b * 8 }, { 234, 100 + l + b * 5 }, { 260, 100 + l - b * 5 }, { 282, 112 + l - b * 9 } }, { 4, 9, 9.5f, 7, 9.5f, 9, 4 }); c.put(brow, HAIR, 1.6f);
    for (int i = 0; i < 46; i++) { const int k = 1 + i * ((int)brow.p.size() - 2) / 46; const float m = brow.p[k].x < 210 ? -1.f : 1.f, x = brow.p[k].x, y = brow.p[k].y - brow.r[k] * .6f * ((i % 3) - .6f); c.hair({ { x, y }, { x + m * 5, y - 5 }, { x + m * 11, y - 7 - i % 4 } }, 1.4f, .3f, rgb(i % 4 ? 0x120A0C : 0x5C4C54)); }
    // the mustache, and the nose that rests on it
    for (int k = 0; k < 2; k++) { auto X = [&](float x) { return k ? 420 - x : x; }; const Blob w({ { X(212), 209 }, { X(184), 212 }, { X(156), 224 }, { X(138), 238 - s * .4f }, { X(126), 239 - s * .7f }, { X(133), 252 - s * .4f }, { X(158), 257 - s * .1f }, { X(188), 250 }, { X(212), 240 } }, 17); c.put(w, HAIR, 2.2f); for (int i = 0; i < 12; i++) { const float u = i / 11.f; c.hair({ { X(204 - u * 14), 216 + u * 6 }, { X(182 - u * 22), 226 + u * 10 - u * s * .3f }, { X(160 - u * 20), 245 + (1 - u) * 8 - u * s * .5f } }, 1, .4f, rgb(i % 3 ? 0x6C5C68 : 0x0C0608)); } }
    const Oval wl(183, 201, 15, 13), wr(237, 201, 15, 13), tip(210, 192, 34, 29); c.group({ &wl, &wr, &tip }, NOSE, 2.8f); for (int k = 0; k < 2; k++) { auto X = [&](float x) { return k ? 420 - x : x; }; c.fill(Oval(X(193), 214, 7, 4, k ? .3f : -.3f), { rgb(0x300C0C), rgb(0x401010), rgb(0x501818), rgb(0x501818), 0 }); c.hair({ { X(176), 191 }, { X(171), 200 }, { X(175), 210 } }, 1.2f, .4f, rgb(0x9C3428)); for (int i = 0; i < 3; i++) c.hair({ { X(191.f + i * 3), 215 }, { X(190.f + i * 3), 220 }, { X(188.f + i * 3), 223 } }, .8f, .3f); }
    for (int i = 0; i < 4; i++) { static const float V[][6] = { { 226, 183, 231, 188, 230, 194 }, { 231, 188, 236, 187, 238, 183 }, { 192, 199, 197, 203, 203, 202 }, { 222, 204, 227, 203, 231, 206 } }; c.hair({ { V[i][0], V[i][1] }, { V[i][2], V[i][3] }, { V[i][4], V[i][5] } }, .7f, .3f, rgb(0xB83440)); }
    c.fill(Oval(280, 178, 4, 3.6f), { rgb(0x401810), rgb(0x6C3020), rgb(0x8C4830), rgb(0xFFFFFF), .3f }); c.hair({ { 281, 177 }, { 285, 172 }, { 289, 173 } }, .8f, .3f);      // his mother has the same one
}
static void drawJugo(Canvas& c, const Pose& p) {
    foot(c, false); foot(c, true); legs(c); trunk(c); leftArm(c); const Limb arm = rightArm(p);
    auto right = [&] { bottle(c, p.hand, p.bottle, &arm); };
    if (!p.drink) right(); head(c, p.face); if (p.drink) right();
}
}
