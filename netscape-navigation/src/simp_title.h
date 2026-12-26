// simp_title.h - the title of SimpCity 2027: a prerendered picture as in 1993. Night, searchlights, a camera that hangs over the roofs, a
// billboard on the tallest one, and Gillian, who is a ring light on four legs now and has just climbed up there.
// World: x to the right along the billboard, y away from the camera, z up. The roof below the billboard is z = 0.
#pragma once

struct ScBulb { float x, y, r; };                            // on the picture. The window lets them blink
struct ScTitlePic { std::vector<u32> px; std::vector<ScBulb> bulbs; };

// ------------------------------------------------------------------ the letters: corners in hundredths, y down, | between outlines
struct ScGlyph { char c; int w; const char* rim; };
static const ScGlyph SC_LETTERS[] = {
    { 'S', 68, "64 0 60 21 28 21 25 25 27 33 62 50 68 62 66 84 50 100 0 100 4 78 40 78 43 72 41 64 8 48 1 36 2 16 16 0" },
    { 'I', 30, "0 0 30 0 25 100 4 100" },
    { 'M', 94, "4 0 30 0 47 45 63 0 88 0 94 100 70 100 67 42 51 84 43 84 26 42 23 100 0 100" },
    { 'P', 66, "0 0 46 0 66 14 66 46 48 62 25 62 23 100 2 100|24 18 40 18 45 24 45 39 39 45 25 45" },
    { 'C', 70, "66 0 63 22 32 22 25 30 26 70 33 78 66 76 70 100 20 100 2 82 0 20 17 0" },
    { 'T', 74, "0 0 74 0 69 21 48 21 45 100 28 100 26 21 4 21" },
    { 'Y', 76, "0 0 26 0 38 36 51 0 76 0 49 58 47 100 28 100 27 58" },
    { '2', 88, "0 0 72 0 88 15 88 46 74 60 27 64 27 75 88 75 86 100 0 100 0 56 13 42 59 38 62 34 62 28 59 25 0 25" },
    { '0', 88, "16 0 72 0 88 16 88 84 72 100 16 100 0 84 0 16|26 30 32 25 56 25 62 30 62 70 56 75 32 75 26 70" },
    { '7', 88, "0 0 88 0 88 27 50 100 18 100 55 27 0 27" },
    { 'L', 58, "0 0 24 0 24 77 58 77 58 100 0 100" },
    { 'V', 76, "0 0 26 0 38 62 50 0 76 0 51 100 25 100" },
    { 'E', 60, "0 0 60 0 60 22 24 22 24 39 54 39 54 60 24 60 24 78 60 78 60 100 0 100" },
    // and for AFTER-LIFE
    { 'Q', 88, "16 0 72 0 88 16 88 80 78 90 92 104 66 104 60 100 16 100 0 84 0 16|26 30 32 25 56 25 62 30 62 70 56 75 32 75 26 70" },
    { 'U', 84, "0 0 25 0 25 72 30 77 54 77 59 72 59 0 84 0 84 84 68 100 16 100 0 84" },
    { 'A', 88, "30 0 58 0 88 100 62 100 57 82 31 82 26 100 0 100|44 34 37 62 51 62" },
    { 'R', 78, "0 0 58 0 74 14 74 46 62 58 80 100 53 100 38 62 25 62 25 100 0 100|25 20 25 42 45 42 50 37 50 25 45 20" },
    { 'F', 58, "0 0 60 0 58 22 24 22 24 40 52 40 52 61 24 61 24 100 0 100" },
    { '-', 40, "0 42 40 42 40 62 0 62" },
    { '^', 98, "0 0 32 0 52 42 70 0 98 0 64 66 72 84 72 112 62 126 40 126 30 112 30 84 38 66 14 22 0 22|47 84 55 84 58 90 58 106 54 111 48 111 44 106 44 90" },   // a lowercase gamma, its loop hangs below the line
};
struct ScInk {                                               // how far the next edge of a letter is, below zero inside. Sampled once
    struct Edge { float x0, y0, x1, y1; }; std::vector<Edge> e; int w = 0, h = 0; float step = 0; std::vector<float> d;
    // to(u, v) says where a corner goes: u runs along the word from 0 to 1, v from 0 at the top to 1
    template <class F> void word(const char* s, float gap, F to) {
        auto glyph = [](char c) -> const ScGlyph& { for (auto& g : SC_LETTERS) if (g.c == c) return g; return SC_LETTERS[1]; }; float all = -gap; for (const char* c = s; *c; c++) all += glyph(*c).w + gap; float x = 0;
        for (; *s; s++) {
            const ScGlyph& g = glyph(*s);
            for (const char* p = g.rim; *p;) { std::vector<PV> r; while (*p && *p != '|') { char* q; const float a = (float)strtol(p, &q, 10), b = (float)strtol(q, &q, 10); r.push_back(to((x + a) / all, b / 100)); p = q; } if (*p) p++; for (size_t i = 0; i < r.size(); i++) { const PV a = r[i], b = r[(i + 1) % r.size()]; e.push_back({ a.x, a.y, b.x, b.y }); } }
            x += g.w + gap;
        }
    }
    float exact(float x, float y) const {
        float best = 9; bool in = false;
        for (auto& k : e) { const float dx = k.x1 - k.x0, dy = k.y1 - k.y0, t = sat(((x - k.x0) * dx + (y - k.y0) * dy) / std::max(1e-9f, dx * dx + dy * dy)); best = std::min(best, hypotf(x - k.x0 - dx * t, y - k.y0 - dy * t)); if ((k.y0 > y) != (k.y1 > y) && x < k.x0 + dx * (y - k.y0) / dy) in = !in; }
        return in ? -best : best;
    }
    void sample(float W, float H, float s) { step = s; w = (int)(W / s) + 2; h = (int)(H / s) + 2; d.resize((size_t)w * h); pRows(h, [&](int j) { for (int i = 0; i < w; i++) d[(size_t)j * w + i] = exact(i * s, j * s); }); }
    float at(float x, float y) const { x = clampv(x / step, 0.f, w - 1.001f); y = clampv(y / step, 0.f, h - 1.001f); const int i = (int)x, j = (int)y; const float a = x - i, b = y - j; const float* p = &d[(size_t)j * w + i]; return mixf(mixf(p[0], p[1], a), mixf(p[w], p[w + 1], a), b); }
};

// ------------------------------------------------------------------ the scene
struct ScTitleScene {
    enum { M_HOUSE, M_RIM, M_STEEL, M_BOARD, M_SIGN, M_LAMP };
    enum { W_STEEL, W_DARK, W_LIGHT, W_RED, W_RUBBER };
    struct Prim { V3 c, h, X, Y, Z; int m; C4 col; bool round; }; struct Hit { float t; V3 n, l; const Prim* q; };   // l: where on the thing
    static constexpr float BW = 2.12f, BH = 2.20f, LEAN = .20f, FRAME = .17f;
    HvCamera C; std::vector<Prim> P; ScInk ink, neon; V3 O, U, V, N, L;     // the billboard: its lower middle, to the right, up, and out of it
    V3 head, HX, HY, HZ; float hs; const ScModel G = { SC_FACES[10], 10 };  // Gillian: where, her axes, how large
    struct Leg { V3 p[4]; }; Leg leg[4]; V3 mid; float reach;

    V3 onBoard(float a, float b, float w = 0) const { return O + U * a + V * b + N * w; }
    V3 ray(float x, float y) const { return norm(C.fwd * C.f + C.right * (x - C.cx) + C.up * (C.cy - y)); }
    V3 seen(float x, float y, float t) const { return C.eye + ray(x, y) * t; }
    V3 body(V3 p) const { return head + (HX * p.x + HY * p.y + HZ * p.z) * hs; }
    static float slope(float a) { return .80f + .055f * a; }  // the line that divides the billboard

    void box(V3 c, V3 h, int m, u32 col, float yaw = 0) { P.push_back({ c, h, { cosf(yaw), sinf(yaw), 0 }, { -sinf(yaw), cosf(yaw), 0 }, { 0, 0, 1 }, m, hex(col), false }); }
    void rod(V3 a, V3 b, float r, int m, u32 col) { const V3 z = norm(b - a), x = norm(hvCross(z, fabsf(z.z) > .8f ? V3{ 0, 1, 0 } : V3{ 0, 0, 1 })); P.push_back({ (a + b) * .5f, { r, r, len(b - a) / 2 }, x, hvCross(z, x), z, m, hex(col), true }); }
    void house(float x, float y, float w, float d, float top, u32 col, float yaw, float rim) {
        const float deep = 13; box({ x, y, top - deep }, { w, d, deep }, M_HOUSE, col, yaw); const V3 X = { cosf(yaw), sinf(yaw), 0 }, Y = { -sinf(yaw), cosf(yaw), 0 }; const float k = .085f, h = rim / 2;
        for (float s : { -1.f, 1.f }) { box(V3{ x, y, top + h } + Y * (s * (d - k)), { w, k, h }, M_RIM, col, yaw); box(V3{ x, y, top + h } + X * (s * (w - k)), { k, d - 2 * k, h }, M_RIM, col, yaw); }
    }
    void vent(V3 p, float r, float h) { rod(p, p + V3{ 0, 0, h }, r * .72f, M_STEEL, 0x8890A0); rod(p + V3{ 0, 0, h }, p + V3{ 0, 0, h + r * .5f }, r, M_STEEL, 0xB8C0D0); }

    ScTitleScene() {
        C = hvLook({ -2.05f, -4.55f, 4.05f }, { -.42f, 0, .62f }, -.075f, 500, 378, 224); L = norm(V3{ -.34f, -.70f, .74f });
        O = { .12f, .42f, .30f }; U = { 1, 0, 0 }; V = { 0, sinf(LEAN), cosf(LEAN) }; N = hvCross(U, V);
        // the houses
        house(.15f, 0, 2.62f, 1.30f, 0, 0xB88848, 0, .24f); house(-4.75f, .9f, 1.35f, 1.5f, -2.3f, 0x58A8E0, .10f, .2f); house(4.95f, 1.1f, 1.15f, 1.35f, -1.15f, 0xF05830, -.06f, .2f); house(1.75f, -3.15f, 1.5f, .85f, -3.3f, 0x9098A8, .05f, .16f);
        house(-2.6f, 5.2f, 1.5f, 1.3f, -5.2f, 0x806898, .2f, .2f); house(8.8f, 5.5f, 1.4f, 1.5f, -4.4f, 0x4880A0, .1f, .2f); house(-8.2f, 4.2f, 1.3f, 1.3f, -5.0f, 0x98705C, .3f, .2f);
        vent({ -5.2f, .5f, -2.3f }, .24f, .30f); vent({ -4.4f, .8f, -2.3f }, .24f, .30f); vent({ 4.5f, .7f, -1.15f }, .26f, .28f); vent({ 5.2f, .8f, -1.15f }, .26f, .28f); vent({ 4.6f, 1.6f, -1.15f }, .15f, .6f); vent({ 5.1f, 1.7f, -1.15f }, .15f, .7f);
        box({ 1.1f, -3.1f, -3.1f }, { .36f, .34f, .2f }, M_STEEL, 0x70788C, .05f); for (int i = 0; i < 3; i++) vent({ 1.85f + i * .36f, -3.2f, -3.3f }, .13f, .30f);
        box({ 2.25f, -.75f, .14f }, { .24f, .20f, .14f }, M_STEEL, 0x807058); vent({ -1.95f, -.85f, 0 }, .13f, .16f);
        // the billboard and what holds it
        P.push_back({ onBoard(0, BH / 2, -.08f), { BW, BH / 2, .08f }, U, V, N, M_BOARD, hex(0xA01828), false });
        for (float a : { -1.75f, -.6f, .6f, 1.75f }) { rod(onBoard(a, .4f, -.13f), { O.x + a, onBoard(0, 0, -.13f).y - .06f, 0 }, .05f, M_STEEL, 0x788090); rod(onBoard(a, 1.5f, -.14f), { O.x + a, 1.12f, 0 }, .035f, M_STEEL, 0x788090); }
        ink.word("SIMPCITY", 8, [&](float u, float v) { const float a = mixf(-BW + .27f, BW - .27f, u), low = slope(a) + .09f, top = BH - .25f; return PV{ a + BW, mixf(top, low, v) }; });
        ink.word("2027", 13, [&](float u, float v) { const float a = mixf(-1.20f, 1.28f, u) + .10f * (.5f - v); return PV{ a + BW, mixf(slope(a) - .10f, .25f, v) }; });
        ink.sample(2 * BW, BH, .0075f);
        // the sign of somebody else, lower left
        { const V3 c = seen(76, 361, 5.6f), n = norm(V3{ -.05f, -.80f, .52f }), x = norm(V3{ 1, -.10f, .16f }), z = norm(n - x * dot(n, x)), y = hvCross(z, x); P.push_back({ c, { .60f, .27f, .05f }, x, y, z, M_SIGN, hex(0x380818), false }); rod(c - z * .08f, c - z * .08f - V3{ 0, 0, 5 }, .05f, M_STEEL, 0x788090); }
        neon.word("LIVE", 14, [](float u, float v) { return PV{ .36f + u * .72f, .42f - v * .30f }; }); neon.sample(1.20f, .54f, .006f);
        // Gillian
        head = seen(134, 122, 4.7f); hs = .54f; const V3 d = ray(134, 122); HZ = norm(d * -1 + C.right * .30f + C.up * .04f); HX = norm(hvCross(C.up + C.right * .13f, HZ)); HY = hvCross(HZ, HX);
        leg[0] = { { body({ .30f, -1.95f, -.25f }), body({ 1.55f, -1.05f, -.95f }), onBoard(-1.42f, BH + .42f, -.10f), onBoard(-1.30f, BH + .02f, -.03f) } };      // over the upper edge
        leg[1] = { { body({ .38f, -2.10f, .10f }), body({ .95f, -1.75f, .55f }), onBoard(-BW - .16f, .98f, .32f), onBoard(-BW + .02f, .80f, .03f) } };          // on the side
        leg[2] = { { body({ -.36f, -1.98f, .05f }), body({ -.98f, -1.70f, .30f }), body({ -1.26f, -2.36f, .50f }), body({ -.96f, -2.84f, .70f }) } };          // still in the air
        leg[3] = { { body({ .05f, -2.25f, .15f }), body({ -.22f, -2.86f, .62f }), { -2.62f, -.85f, .72f }, { -2.40f, -1.0f, .24f } } };                         // on the edge of the roof
        mid = body({ 0, -1.0f, 0 }); reach = 0; for (auto& l : leg) for (V3 p : l.p) reach = std::max(reach, len(p - mid) + .3f); reach = std::max(reach, 1.75f * hs + hs);
    }

    // ---- the machine she is
    PHit walker(V3 w) const {
        PHit h = { 9, W_STEEL }; auto add = [&](float d, int m) { if (d < h.d) h = { d, m }; }; const V3 q = w - head, p = V3{ dot(q, HX), dot(q, HY), dot(q, HZ) } * (1 / hs);
        { const float r = hypotf(p.x, p.y); add(slab(fabsf(r - 1.46f) - .20f, p.z + .36f, .10f, .05f) * hs, W_DARK); add(slab(fabsf(r - 1.46f) - .145f, p.z + .25f, .05f, .03f) * hs, W_LIGHT); }
        { const float r = hypotf(p.x, p.z + .13f), k = p.y + 1.06f; add((slab(r - .38f, k, .11f, .04f)) * hs, W_STEEL); add((slab(r - .42f, k + .13f, .05f, .03f)) * hs, W_DARK); add((r - .17f < fabsf(p.y + 1.5f) - .4f ? fabsf(p.y + 1.5f) - .4f : r - .17f) * hs * .8f, W_STEEL); }
        { const V3 b = p - V3{ 0, -2.02f, -.02f }; const float d = pEl(b, { 0, 0, 0 }, { .56f, .42f, .52f }); add(d * hs, W_DARK); add(std::max(d - .035f, fabsf(b.y) - .075f) * hs, W_STEEL); add((len(b - V3{ .0f, .14f, .47f }) - .10f) * hs, W_RED); for (int s : { -1, 1 }) add((len(b - V3{ s * .27f, -.16f, .40f }) - .05f) * hs, W_STEEL); add(sdCaps(p, { 0, -1.85f, -.34f }, { 0, -1.55f, -.36f }, .10f) * hs, W_STEEL); }
        for (auto& l : leg) {
            float r = .062f; for (int i = 0; i < 3; i++) { add(sdCaps(w, l.p[i], l.p[i + 1], i == 2 ? .034f : r - i * .012f), i == 1 ? W_DARK : W_STEEL); if (i) { const V3 e = w - l.p[i]; const float z = dot(e, HZ), a = sqrtf(std::max(0.f, dot(e, e) - z * z)), R = i == 1 ? .135f : .105f; add(slab(a - R, fabsf(z) - .058f, .032f, .012f), W_STEEL); add(slab(a - R * .52f, z, .105f, .012f), W_DARK); } }
            const V3 f = l.p[3], down = norm(f - l.p[2]), s = norm(hvCross(down, HZ)), o = hvCross(s, down); for (int i = 0; i < 3; i++) { const V3 out = i == 0 ? s : i == 1 ? s * -.6f + o * .8f : s * -.6f - o * .8f; const V3 k = f - down * .05f + out * .10f; add(sdCaps(w, f - down * .10f, k, .026f), W_STEEL); add(sdCaps(w, k, f + down * .05f + out * .085f, .022f), W_RUBBER); }
        }
        return h;
    }
    PHit face(V3 p, bool fine) const { PHit h = G.at(p, fine); h.d = std::max(h.d, -(p.y + 1.04f)); return h; }
    static bool ball(V3 o, V3 d, V3 c, float r, float& t0, float& t1) { const V3 q = o - c; const float b = dot(q, d), k = b * b - dot(q, q) + r * r; if (k <= 0) return false; t0 = std::max(0.f, -b - sqrtf(k)); t1 = -b + sqrtf(k); return t1 > 0; }

    // ---- what a ray meets
    static bool meets(const Prim& q, V3 o, V3 d, float far_, Hit& h) {
        const V3 e = o - q.c, a = { dot(e, q.X), dot(e, q.Y), dot(e, q.Z) }, b = { dot(d, q.X), dot(d, q.Y), dot(d, q.Z) }; float t0 = -1e9f, t1 = 1e9f; V3 n = {}; const float A[] = { a.x, a.y, a.z }, B[] = { b.x, b.y, b.z }, H[] = { q.h.x, q.h.y, q.h.z }; const V3 X[] = { q.X, q.Y, q.Z };
        if (q.round) { const float i = b.x * b.x + b.y * b.y, j = a.x * b.x + a.y * b.y, k = a.x * a.x + a.y * a.y - q.h.x * q.h.x; if (i < 1e-7f) { if (k > 0) return false; } else { const float s = j * j - i * k; if (s <= 0) return false; t0 = (-j - sqrtf(s)) / i; t1 = (-j + sqrtf(s)) / i; n = (q.X * (a.x + b.x * t0) + q.Y * (a.y + b.y * t0)) * (1 / q.h.x); } }
        for (int i = q.round ? 2 : 0; i < 3; i++) { if (fabsf(B[i]) < 1e-7f) { if (fabsf(A[i]) > H[i]) return false; continue; } const float s = B[i] > 0 ? -1.f : 1.f, u = (s * H[i] - A[i]) / B[i], v = (-s * H[i] - A[i]) / B[i]; if (u > t0) { t0 = u; n = X[i] * s; } t1 = std::min(t1, v); }
        if (t0 > t1 || t0 < .002f || t0 > far_) return false; h = { t0, n, a + b * t0, &q }; return true;
    }
    float letters(float a, float b, float w) const {         // raised, and cut to a ridge in the middle
        const float d = ink.at(a + BW, b), low = b < slope(a) ? .8f : 1.f; return std::max(d, w - (.055f + low * std::min(.085f, std::max(0.f, -d) * 1.15f))) * .62f;
    }
    float shadow(V3 p, V3 n) const {
        p = p + n * .012f; Hit h; for (auto& q : P) if (meets(q, p, L, 30, h)) return 0; float a, b; if (!ball(p, L, mid, reach, a, b)) return 1;
        float r = 1; for (float t = a + .03f; t < b && r > .02f;) { const float d = walker(p + L * t).d; if (d < .002f) return 0; r = std::min(r, 12 * d / std::max(.2f, t)); t += clampv(d, .02f, .5f); }
        if (ball(p, L, head, hs * .75f, a, b)) r = std::min(r, .15f); return sat(r);
    }
    C4 sky(float x, float y) const {
        const float h = y / SC_H; C4 c = mixc(hex(0x000006), hex(0x080890), smooth(-.05f, 1.05f, h)); static const float B[][5] = { { 60, 560, -.52f, .10f, .8f }, { 190, 640, -.10f, .11f, 1.f }, { 330, 700, .10f, .09f, .8f }, { 470, 640, .14f, .11f, 1.f }, { 440, 560, .62f, .12f, 1.f }, { 760, 600, -.40f, .06f, .8f } };
        for (auto& b : B) { const float dx = x - b[0], dy = b[1] - y, a = atan2f(dx, dy), k = fabsf(a - b[2]) / b[3]; if (k < 1) { const float s = b[4] * (.52f + .26f * k) * smooth(-200, 260, y); c = { c.r + .05f * s, c.g + .13f * s, c.b + .75f * s, 1 }; } } return satc(c);
    }
    C4 metal(C4 own, V3 n, V3 d, float sh) const {           // it reflects a night with one bright side
        const V3 r = d - n * (2 * dot(d, n)); const float e = dot(r, C.up), s = dot(r, C.right), k = .10f + .30f * smooth(-.2f, .9f, e) + .75f * smooth(.10f, .30f, e) * smooth(.62f, .38f, e) * smooth(.9f, -.3f, s), sp = powf(sat(dot(r, L)), 26) * sh; const float low = smooth(.1f, -.8f, e) * .30f;
        return { own.r * k + sp + low * .10f, own.g * k + sp + low * .16f, own.b * k + sp + low * .75f, 1 };
    }
    C4 wall(const Prim& q, V3 l, V3 n, V3 d, float lit) const {
        const bool side = fabsf(dot(n, q.X)) > .5f, main = q.c.x == .15f; const float half = side ? q.h.y : q.h.x, u = (side ? l.y : l.x) + half, v = q.h.z - l.z; C4 c = mulc(q.col, .16f + .95f * lit); if (main) c = mulc(c, .92f + .16f * bNoise(u * 3, v * .6f, 5));
        const float cols = std::max(2.f, floorf(2 * half / (main ? .86f : .62f) + .5f)), cw = 2 * half / cols, rh = main ? .80f : .62f, a = fractf(u / cw), b = fractf((v - (main ? .16f : .12f)) / rh); const int i = (int)(u / cw), j = (int)floorf((v - .14f) / rh);
        if (j >= 0) {
            const float x0 = main ? .10f : .16f, x1 = 1 - x0, y0 = .22f, y1 = .82f; if (a > x0 && a < x1 && b > y0 && b < y1) {
                const float du = std::min(a - x0, x1 - a) * cw, up = (b - y0) * rh, dn = (y1 - b) * rh; const bool on = hash2(i, j, 40 + (int)(q.h.x * 100) + side) % 11 == 0; const V3 r = d - n * (2 * dot(d, n)); const float sheen = smooth(.52f, .60f, fractf(u * .42f + v * .55f + r.x * .4f)) * smooth(.95f, .87f, fractf(u * .42f + v * .55f + r.x * .4f));
                c = on ? mixc(hex(0xFFFFC0), hex(0xF8C040), b) : mixc(hex(0x04041C), hex(0x2038B0), sheen * .8f + .12f); if (up < .055f || (a - x0) * cw < .035f) c = mulc(q.col, .10f + .12f * lit); else if (fabsf(a - .5f) * cw < .014f && !on) c = mulc(q.col, .20f); (void)du; (void)dn;
            } else if (b >= y1 && b < y1 + .06f && a > x0 && a < x1) c = mulc(q.col, .35f + 1.1f * lit);
        }
        return mixc(c, hex(0x04043C), smooth(.8f, 9.5f, v) * .92f);   // the street is far down
    }
    C4 board(float a, float b, V3 d, float lit) const {
        const float e = std::min(BW - fabsf(a), std::min(b, BH - b)); if (e < FRAME) return mulc(hex(e < .02f || e > FRAME - .022f ? 0xE0B060 : 0x481018), .25f + .9f * lit);
        const float cut = b - slope(a); C4 c;
        if (fabsf(cut) < .028f) return mulc(hex(cut > 0 ? 0xFFF0C0 : 0x907040), .3f + .85f * lit);
        if (cut < 0) c = mixc(hex(0x180848), hex(0x7818A0), sat((a + BW) / (2 * BW) * 1.0f + .15f * sinf(b * 9)));
        else if (a < -.05f + .16f * (b - 1.5f)) {           // hearts on red, broken like glass
            const float x = fractf(a * 1.7f + (floorf(b * 1.9f) != 2 ? .5f : 0)) - .5f, y = fractf(b * 1.9f) - .52f, u = x * 2.9f, v = y * 2.9f, k = u * u + v * v - 1; const bool heart = k * k * k - u * u * v * v * v < 0; const float g = scCells(a * 3.1f + 20, b * 3.1f + 20, 9);
            c = mulc(hex(heart ? 0xE01838 : 0x780818), .62f + .62f * g);
        } else if (a < -.02f + .16f * (b - 1.5f)) c = hex(0xFFF0C0);
        else { const float w = b * .9f + a * .35f; c = mixc(hex(0x585C70), hex(0xD8E0F0), .5f + .5f * sinf(w * 3.4f + .5f)); c = mulc(c, .92f + .16f * bNoise(a * 2.2f, b * 60, 6)); }   // brushed steel
        (void)d; return mulc(c, .25f + .90f * lit);
    }

    C4 look(float x, float y, int& what) const {             // what: 0 the sky, 1 the front of the billboard, 2 anything else
        const V3 d = ray(x, y), o = C.eye; Hit best = { 1e9f, {}, {}, nullptr }, h; for (auto& q : P) if (meets(q, o, d, best.t, h)) best = h; float far_ = best.t; int kind = best.q ? 1 : 0; V3 at = {}; PHit wh = {}; float a0, a1;
        {   // the letters stand in front of the board
            const float dn = dot(d, N), w0 = dot(o - O, N); if (dn < 0) { float t = (.15f - w0) / dn; const float end = std::min(far_, (0 - w0) / dn); for (int i = 0; i < 60 && t < end; i++) { const V3 p = o + d * t - O; const float a = dot(p, U), b = dot(p, V); if (fabsf(a) > BW || b < 0 || b > BH) { t += .02f; continue; } const float k = letters(a, b, dot(p, N)); if (k < .0012f) { far_ = t; kind = 2; at = p; break; } t += std::max(k, .002f); } } }
        if (ball(o, d, mid, reach, a0, a1)) { a1 = std::min(a1, far_); float t = a0; for (int i = 0; i < 130 && t < a1; i++) { wh = walker(o + d * t); if (wh.d < .0014f) { far_ = t; kind = 3; break; } t += wh.d * .9f; } }
        if (ball(o, d, head, 1.42f * hs, a0, a1)) { a1 = std::min(a1, far_); const V3 q = o - head, O2 = V3{ dot(q, HX), dot(q, HY), dot(q, HZ) } * (1 / hs), D = { dot(d, HX), dot(d, HY), dot(d, HZ) }; float t = a0 / hs; const float end = a1 / hs; for (int i = 0; i < 100 && t < end; i++) { const V3 p = O2 + D * t; const PHit k = face(p, false); if (k.d < .006f) { far_ = t * hs; kind = 4; at = p; wh = k; break; } t += k.d * .82f; } if (kind == 4) { for (int i = 0; i < 3; i++) t += face(O2 + D * t, true).d * .8f; at = O2 + D * t; wh.m = G.at(at, false).m; } }
        what = kind == 0 ? 0 : 2; if (!kind) return sky(x, y);
        const V3 p = o + d * far_; auto glow = [&](V3 q, V3 n) { const V3 v = head + HZ * .1f - q; const float r = dot(v, v); return 1.1f * sat(dot(norm(v), n)) / (1 + 2.2f * r); };   // her own light
        if (kind == 4) { auto fine = [&](V3 q) { return face(q, true); }; return satc(mulc(scSkinned(G, wh, at, pNormal(fine, at, .006f)), 1.08f)); }
        if (kind == 3) {
            const V3 n = pNormal([&](V3 q) { return walker(q); }, p, .0016f); if (wh.m == W_LIGHT) { const V3 q = p - head; const float k = fractf(atan2f(dot(q, HY), dot(q, HX)) / TAU * 28); return k < .10f ? hex(0xE8B060) : mixc(hex(0xFFE8A8), hex(0xFFFFFF), sat(dot(n, HZ) * 1.3f - .3f)); }
            const float sh = shadow(p, n); if (wh.m == W_RED) return satc(addc(hex(0xE01020), powf(sat(dot(d - n * (2 * dot(d, n)), L)), 20))); if (wh.m == W_RUBBER) return mulc(hex(0x60586C), .3f + .7f * sat(dot(n, L)) * sh); C4 c = metal(hex(wh.m == W_DARK ? 0x68688A : 0xE0E4F4), n, d, sh); const float k = .35f * sat(dot(n, L)) * sh; return satc({ c.r + k * .5f, c.g + k * .5f, c.b + k * .56f, 1 });
        }
        if (kind == 2) {
            const float a = dot(at, U), b = dot(at, V), e = .005f, w = dot(at, N); auto f = [&](float i, float j, float k) { return letters(a + i, b + j, w + k); }; const V3 l = norm({ f(e, 0, 0) - f(-e, 0, 0), f(0, e, 0) - f(0, -e, 0), f(0, 0, e) - f(0, 0, -e) }); const V3 n = U * l.x + V * l.y + N * l.z; const bool year = b < slope(a); const float up = year ? sat((b - .25f) / .5f) : sat((b - slope(a) - .1f) / 1.05f), nl = sat(dot(n, L)), wallish = sat(1.2f - l.z * 1.5f);
            const V3 r = d - n * (2 * dot(d, n)); const float sp = powf(sat(dot(r, L)), 18); C4 c = year ? mixc(hex(0xD01070), hex(0x50F0E8), smooth(.25f, .75f, up)) : mixc(hex(0xC87808), hex(0xFFF060), up); c = mulc(c, .10f + 1.15f * nl); if (wallish > .3f && nl < .35f) c = mulc(year ? hex(0x500840) : hex(0x683000), .5f + nl); return satc(addc(c, sp * .75f));
        }
        const Prim& q = *best.q; const V3 n = best.n, l = best.l; const float sh = shadow(p, n), lit = sat(dot(n, L)) * sh + glow(p, n);
        switch (q.m) {
        case M_HOUSE: if (n.z > .5f) { const float g = bNoise(l.x * 7, l.y * 7, 12), s = fractf(l.x * 1.1f) < .02f ? .6f : 1.f; return satc(mulc(mixc(q.col, hex(0x302838), .45f), (.12f + .62f * lit) * s * (.80f + .4f * g))); } return satc(wall(q, l, n, d, lit));
        case M_RIM: return satc(mulc(q.col, (n.z > .5f ? .30f : .16f) + (n.z > .5f ? 1.05f : .85f) * lit));
        case M_BOARD: if (l.z > q.h.z - .001f) {
            what = 1; const V3 b = p - O; const float a = dot(b, U), v = dot(b, V); float s = 1; for (float t = .012f; t < .30f && s > 0;) { const float k = letters(a + dot(L, U) * t, v + dot(L, V) * t, dot(L, N) * t); if (k < .001f) s = 0; t += std::max(k, .006f); } return satc(board(a, v, d, sat(dot(n, L)) * sh * mixf(.35f, 1, s) + glow(p, n)));
        } return satc(mulc(hex(0xC02838), .18f + .8f * lit));
        case M_SIGN: { if (l.z < q.h.z - .001f) return mulc(hex(0x903040), .3f + lit); const float a = l.x + .60f, b = l.y + .27f, e = std::min(std::min(a, 1.20f - a), std::min(b, .54f - b)); if (e < .035f) return hex(0xD8D8E8); if (e > .055f && e < .075f) return hex(0xFF2040); if (hypotf(a - .20f, b - .27f) < .075f) return hex(0xFF3048); const float k = neon.at(a, b); if (k < 0) return k > -.012f ? hex(0xFF50A0) : hex(0xFFE0F0); return mixc(hex(0x200010), hex(0xB01050), smooth(.09f, 0, k)); }
        default: return satc(metal(q.col, n, d, sh)); }
    }
};

// ------------------------------------------------------------------ from the scene to a picture of its time
static ScTitlePic scTitle() {
    const ScTitleScene S; ScTitlePic o; std::vector<C4> px((size_t)SC_W * SC_H); std::vector<u8> what((size_t)SC_W * SC_H);
    pRows(SC_H, [&](int y) { for (int x = 0; x < SC_W; x++) {   // two looks for each dot, and two more where they do not agree
        static const float AT[4][2] = { { .25f, .25f }, { .75f, .75f }, { .75f, .25f }, { .25f, .75f } }; C4 s = { 0, 0, 0, 1 }, first = s; int seen_[3] = {}, n = 0;
        while (n < 4) { int w = 0; const C4 c = S.look(x + AT[n][0], y + AT[n][1], w); s.r += c.r; s.g += c.g; s.b += c.b; seen_[w]++; n++; if (n == 1) first = c; if (n == 2 && seen_[w] == 2 && fabsf(c.r - first.r) + fabsf(c.g - first.g) + fabsf(c.b - first.b) < .07f) break; }
        px[(size_t)y * SC_W + x] = mulc(s, 1.f / n); what[(size_t)y * SC_W + x] = (u8)(seen_[0] == n ? 0 : seen_[1] == n ? 1 : 2);
    } });
    o.px.resize(px.size()); const ScCrushT<40> few(px); pRows(SC_H, [&](int y) { for (int x = 0; x < SC_W; x++) o.px[(size_t)y * SC_W + x] = few.at(px[(size_t)y * SC_W + x], x, y); });
    auto star = [&](int x, int y, u32 c) { if (x >= 0 && y >= 0 && x < SC_W && y < SC_H && !what[(size_t)y * SC_W + x]) o.px[(size_t)y * SC_W + x] = c; };
    for (int i = 0; i < 260; i++) { const int x = hash2(i, 1, 5) % SC_W, y = hash2(i, 2, 5) % SC_H; static const u32 T[] = { 0x5858C0, 0x9098F0, 0x7078D8, 0xFFFFFF }; star(x, y, T[i % 4]); if (i % 9 == 0) { for (int k : { -1, 1 }) { star(x + k, y, 0x8088E8); star(x, y + k, 0x8088E8); star(x + 2 * k, y, 0x3038A8); star(x, y + 2 * k, 0x3038A8); } star(x, y, 0xFFFFFF); } }
    // the bulbs go around the frame. Where a claw is, there is none to be seen
    const float m = ScTitleScene::FRAME / 2, w = ScTitleScene::BW - m, h = ScTitleScene::BH - 2 * m; const int nx = 27, ny = 14; auto bulb = [&](float a, float b) { float x, y, z; if (!hvPlace(S.C, S.onBoard(a, b, .03f), x, y, z)) return; const int i = (int)x, j = (int)y; if (i < 3 || j < 3 || i >= SC_W - 3 || j >= SC_H - 3) return; for (int k = -2; k <= 2; k += 2) if (what[(size_t)(j + k) * SC_W + i] != 1 || what[(size_t)j * SC_W + i + k] != 1) return; o.bulbs.push_back({ x, y, .050f * S.C.f / z }); };
    for (int i = 0; i < nx; i++) bulb(-w + 2 * w * i / nx, m + h); for (int i = 0; i < ny; i++) bulb(w, m + h - h * i / ny); for (int i = 0; i < nx; i++) bulb(w - 2 * w * i / nx, m); for (int i = 0; i < ny; i++) bulb(-w, m + h * i / ny);
    return o;
}
