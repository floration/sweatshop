// boot.h - the picture DoorWays 97 shows while it starts: a door standing on a cloud, day outside, night inside.
// Goochie picked it out of twenty. The other nineteen are in the git history, in src\bootlogo.h.
#pragma once

// ------------------------------------------------------------------ the paint box: smooth shapes on a float canvas
static Path lgText(const str& s, const char* font, float x, float base, float em, float track = 0, int al = 0) {   // al: -1 starts at x, 0 is centered on it, 1 ends there
    int f = fontId(font); if (f < 0) f = std::max(0, fontId("arial")); Path o; float w = 0; for (char c : s) w += glyph(f, (wchar_t)c).adv * em + track; w -= track;
    float at = al < 0 ? x : al > 0 ? x - w : x - w / 2; for (char c : s) { Glyph g = glyph(f, (wchar_t)c); o.add(g.p.xf({ em, 0, 0, em, at, base })); at += g.adv * em + track; } return o;
}
struct LgName { Path a, b; };   // the name and the year, side by side and centered together
static LgName lgName(const char* f1, const char* f2, float base, float em, float gap, float track = 0, const char* s = "DoorWays", float mid = 512) { LgName n = { lgText(s, f1, 0, base, em, track, -1), lgText("97", f2, 0, base, em, track, -1) }; V2 a, b, c, d; n.a.bounds(a, b); n.b.bounds(c, d); float w = b.x - a.x + gap + d.x - c.x, x = mid - w / 2; n.a.xf({ 1, 0, 0, 1, x - a.x, 0 }); n.b.xf({ 1, 0, 0, 1, x + b.x - a.x + gap - c.x, 0 }); return n; }
static float lgCloud(float x, float y, int s) { return pfbm(x, y, 4096, 4096, s, 6); }
static const int LGW = 1024, LGH = 768;   // the canvas. The screen gets a copy in its own size
struct LG {
    std::vector<C4> p; LG() : p((size_t)LGW * LGH, C4{ 0, 0, 0, 1 }) {}
    void mix(int x, int y, C4 c, float k) { if (x < 0 || y < 0 || x >= LGW || y >= LGH) return; C4& d = p[(size_t)y * LGW + x]; float a = c.a * k; d = { mixf(d.r, c.r, a), mixf(d.g, c.g, a), mixf(d.b, c.b, a), 1 }; }
    template <class F> void each(F f) { for (int y = 0; y < LGH; y++) for (int x = 0; x < LGW; x++) mix(x, y, f(x + .5f, y + .5f), 1); }
    static std::vector<float> cover(const Path& q, Box& b, int pad = 0) {   // how much of every pixel is inside, from 4 x 4 looks
        const int S = 4; Reg r = fillPath(q, { (float)S, 0, 0, (float)S, 0, 0 }, LGW * S, LGH * S, 0, false); if (!r.ok()) { b = { 0, 0, 0, 0 }; return {}; } int x0 = r.x0 / S - pad, y0 = r.y0 / S - pad, x1 = (r.x0 + r.w) / S + 1 + pad, y1 = (r.y0 + r.h) / S + 1 + pad; b = { x0, y0, x1 - x0, y1 - y0 };
        std::vector<float> c((size_t)b.w * b.h, 0.f); for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) if (r.m[(size_t)y * r.w + x]) c[(size_t)((y + r.y0) / S - y0) * b.w + (x + r.x0) / S - x0] += 1.f / (S * S); return c;
    }
    template <class F> void fill(const Path& q, F f) { Box b; auto c = cover(q, b); for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) if (float k = c[(size_t)y * b.w + x]) mix(b.x + x, b.y + y, f(b.x + x + .5f, b.y + y + .5f), k); }
    void ink(const Path& q, u32 c, float a = 1) { C4 k = hex(c, a); fill(q, [&](float, float) { return k; }); }
    void soft(const Path& q, float dx, float dy, float blur, u32 c, float a) {
        int n = std::max(1, (int)(blur / 2)); Path m = q; m.xf({ 1, 0, 0, 1, dx, dy }); Box b; auto v = cover(m, b, n * 3 + 1); if (v.empty()) return; std::vector<float> t(v.size());
        for (int pass = 0; pass < 3; pass++) { for (int y = 0; y < b.h; y++) { float s = 0; for (int x = -n; x < b.w; x++) { if (x + n < b.w) s += v[(size_t)y * b.w + x + n]; if (x - n - 1 >= 0) s -= v[(size_t)y * b.w + x - n - 1]; if (x >= 0) t[(size_t)y * b.w + x] = s / (2 * n + 1); } } for (int x = 0; x < b.w; x++) { float s = 0; for (int y = -n; y < b.h; y++) { if (y + n < b.h) s += t[(size_t)(y + n) * b.w + x]; if (y - n - 1 >= 0) s -= t[(size_t)(y - n - 1) * b.w + x]; if (y >= 0) v[(size_t)y * b.w + x] = s / (2 * n + 1); } } }
        C4 k = hex(c, a); for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) mix(b.x + x, b.y + y, k, sat(v[(size_t)y * b.w + x]));
    }
    // as w x h dots, each the average of what it covers, and down to the 32768 colors of a good 1997 graphics card
    static std::vector<u32> shrink(const std::vector<C4>& p, int w, int h) {
        std::vector<u32> o((size_t)w * h); static const int B[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } }; const float kx = LGW / (float)w, ky = LGH / (float)h;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            const float x0 = x * kx, x1 = x0 + kx, y0 = y * ky, y1 = y0 + ky; float r = 0, g = 0, b = 0, sum = 0;
            for (int j = (int)y0; j < LGH && j < y1 - 1e-3f; j++) for (int i = (int)x0; i < LGW && i < x1 - 1e-3f; i++) { const float k = (std::min(x1, i + 1.f) - std::max(x0, (float)i)) * (std::min(y1, j + 1.f) - std::max(y0, (float)j)); const C4& c = p[(size_t)j * LGW + i]; r += c.r * k; g += c.g * k; b += c.b * k; sum += k; }
            const float d = (B[y & 3][x & 3] + .5f) / 16; auto q = [&](float v) { return (u32)(clampv(floorf(sat(v / sum) * 31 + d), 0.f, 31.f) * 255 / 31 + .5f); }; o[(size_t)y * w + x] = q(r) << 16 | q(g) << 8 | q(b); }
        return o;
    }
};

// ------------------------------------------------------------------ the 3D program: distances, one lamp, soft shadows
struct LgHit{ float d; int m; };
static LgHit lgMin(LgHit a, LgHit b) { return a.d < b.d ? a : b; }
static V3 lgX(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static V3 lgTurn(V3 p, float a) { float c = cosf(a), s = sinf(a); return { p.x * c + p.z * s, p.y, -p.x * s + p.z * c }; }
template <class M> static V3 lgNormal(const M& map, V3 p) { const float e = .0012f; return norm({ map({ p.x + e, p.y, p.z }).d - map({ p.x - e, p.y, p.z }).d, map({ p.x, p.y + e, p.z }).d - map({ p.x, p.y - e, p.z }).d, map({ p.x, p.y, p.z + e }).d - map({ p.x, p.y, p.z - e }).d }); }
template <class M> static float lgShade(const M& map, V3 p, V3 l, float far_, float k) { float r = 1, t = .02f; for (int i = 0; i < 60 && t < far_; i++) { float d = map(p + l * t).d; if (d < .0008f) return 0; r = std::min(r, k * d / t); t += clampv(d, .012f, .3f); } return sat(r); }
template <class M> static float lgAo(const M& map, V3 p, V3 n) { float o = 0, w = 1; for (int i = 1; i <= 4; i++) { float h = .06f * i; o += (h - map(p + n * h).d) * w; w *= .7f; } return sat(1 - 1.8f * o); }
// shade(p, n, ray, material, distance) and miss(ray) give a color; alpha 0 leaves what was there
template <class M, class S, class B> static void lgMarch(LG& g, V3 eye, V3 look, float zoom, float cx, float cy, const M& map, const S& shade, const B& miss, float far_ = 30) {
    V3 f = norm(look - eye), r = norm(lgX(f, { 0, 1, 0 })), u = lgX(r, f); std::atomic<int> row(0); std::vector<std::thread> th;
    for (int k = 0; k < 8; k++) th.emplace_back([&] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); for (int y; (y = row++) < LGH;) for (int x = 0; x < LGW; x++) {
        C4 sum = { 0, 0, 0, 0 }; for (int s = 0; s < 4; s++) { float X = (x + .25f + .5f * (s & 1) - cx) / zoom, Y = (cy - y - .25f - .5f * (s >> 1)) / zoom; V3 d = norm(f + r * X + u * Y); float t = 0; LgHit h = { 0, 0 }; bool hit = false; for (int i = 0; i < 160 && t < far_; i++) { h = map(eye + d * t); if (h.d < .0008f + t * .0002f) { hit = true; break; } t += h.d * .85f; } C4 c; if (hit) { V3 p = eye + d * t; c = shade(p, lgNormal(map, p), d, h.m, t); } else c = miss(d); c = satc(c); sum.r += c.r * c.a; sum.g += c.g * c.a; sum.b += c.b * c.a; sum.a += c.a; }
        if (sum.a > 0) g.mix(x, y, { sum.r / sum.a, sum.g / sum.a, sum.b / sum.a, sum.a / 4 }, 1); } }); for (auto& t : th) t.join();
}
enum { LM_FRAME, LM_LEAF, LM_KNOB, LM_PORT };
static const float DW = 1.f, DH = 2.1f;   // the hole the door fits in
static LgHit lgLeaf(V3 q) {   // the hinge is x = 0, the door goes to the right
    float d = sdBox(q - V3{ DW / 2, DH / 2, 0 }, { DW / 2 - .012f, DH / 2 - .012f, .032f }) - .006f; float z = fabsf(q.z); for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { V3 c = { q.x - (i ? .705f : .295f), q.y - (j ? 1.42f : .52f), z - .045f }; V3 h = { .145f, j ? .48f : .30f, .022f }; float cut = sdBox(c, h) - .006f; d = std::max(d, -cut); d = std::min(d, sdBox({ c.x, c.y, z - .02f }, { h.x - .045f, h.y - .045f, .006f }) - .010f); }
    V3 k = { q.x - .90f, q.y - .98f, z }; float kn = std::min(len(k - V3{ 0, 0, .105f }) - .048f, sdBox(k, { .012f, .012f, .1f }) - .01f); kn = std::min(kn, slab(hypotf(k.x, k.y) - .05f, z - .04f, .012f, .006f)); return lgMin({ d, LM_LEAF }, { kn, LM_KNOB });
}
static float lgFrame(V3 p) { float o = sdBox(p - V3{ 0, (DH + .13f) / 2, 0 }, { DW / 2 + .12f, (DH + .13f) / 2, .075f }) - .012f, i = sdBox(p - V3{ 0, DH / 2 - .5f, 0 }, { DW / 2 + .008f, DH / 2 + .508f, 1 }); float lip = sdBox(p - V3{ 0, DH + .17f, 0 }, { DW / 2 + .17f, .035f, .11f }) - .01f; return std::min(std::max(o, -i), lip); }

// ------------------------------------------------------------------ the picture
static C4 lgDaySky(float x, float y) { float h = y / LGH; C4 c = mixc(hex(0x2F6FC4), hex(0xBFE0F4), powf(h, .8f)); float n = lgCloud(x * .0052f + 3, y * .0088f + 1, 21), m = smooth(.47f, .66f, n + .08f * h), l = lgCloud(x * .0052f + 3 - .10f, y * .0088f + 1 - .16f, 21); return mixc(c, mixc(hex(0xFFFFFF), hex(0xA9BCD6), sat((l - n + .06f) * 3.6f)), m); }
static C4 lgStars(float x, float y, int s) { float v = 0; for (int k = 0; k < 2; k++) { float q = k ? 17.f : 29.f; int i = (int)floorf(x / q), j = (int)floorf(y / q); if (hashf(i, j, s + k) < .34f) { float a = (i + .2f + .6f * hashf(i, j, s + 7)) * q, b = (j + .2f + .6f * hashf(i, j, s + 8)) * q, r = .6f + 1.3f * powf(hashf(i, j, s + 9), 4) * (2 - k); v += sat(r + .6f - hypotf(x - a, y - b)) * (.45f + .55f * hashf(i, j, s + 5)); } } return { v, v, v, 1 }; }
// One bank of cloud, made of balls that flow into each other. haze: 0 is near and white, 1 is as blue as the sky
struct LgPuff { float x, y, r; };
static void lgBank(LG& g, const std::vector<LgPuff>& v, float haze, int seed) {
    float x0 = 1e9f, y0 = 1e9f, x1 = 0, y1 = 0;
    for (auto& q : v) { x0 = std::min(x0, q.x - q.r); x1 = std::max(x1, q.x + q.r); y0 = std::min(y0, q.y - q.r); y1 = std::max(y1, q.y + q.r); }
    const int X = (int)x0 - 24, Y = (int)y0 - 24, W = (int)(x1 - x0) + 48, H = (int)(y1 - y0) + 48;
    std::vector<float> high((size_t)W * H), in((size_t)W * H);
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
        const float a = X + i + .5f, b = Y + j + .5f;        // the edges curl a little
        auto curl = [&](float u, int s) { return pfbm(a * .022f + u, b * .026f + 7, 4096, 4096, s, 3) - .5f; };
        const float px = a + 46 * curl(7, seed), py = b + 40 * curl(70, seed + 9), K = 15;
        float sum = 0, all = 0;
        for (auto& q : v) { const float d = hypotf(px - q.x, py - q.y); all += expf((q.r - d) / 7); sum += expf(.62f * (q.r * q.r - d * d) / q.r / K); }
        in[(size_t)j * W + i] = 7 * logf(all + 1e-9f); high[(size_t)j * W + i] = K * logf(1 + sum);
    }
    const V3 L = norm({ .42f, .72f, .55f });
    for (int j = 1; j + 1 < H; j++) for (int i = 1; i + 1 < W; i++) {
        const size_t at = (size_t)j * W + i; const float wisp = 9 * (lgCloud((X + i) * .035f + 30, (Y + j) * .045f + 30, seed + 3) - .5f), a = smooth(0, 15, in[at] + wisp); if (a <= 0) continue;
        const V3 n = norm({ (high[at - 1] - high[at + 1]) * .5f, (high[at + W] - high[at - W]) * .5f, .85f });
        const float low = sat((Y + j - y0) / (y1 - y0)), light = sat(.46f + .60f * dot(n, L) - .26f * low * low);
        C4 c = mixc(hex(0x9DB6D8), hex(0xFFFFFF), smooth(.12f, .86f, light)); c = mixc(c, hex(0xA9CBEB), haze); c.a = a; g.mix(X + i, Y + j, c, 1);
    }
}
static float lgHinges(V3 q) { float d = 9; for (float y : { .30f, 1.05f, 1.80f }) d = std::min(d, slab(hypotf(q.x + .012f, q.z) - .024f, q.y - y, .075f, .006f)); return d; }
static void lgPaint(LG& g) {   // it is day here and night in there. The door opens towards whoever is waiting, on three hinges at the front of the frame
    g.each(lgDaySky); lgBank(g, { { 205, 505, 30 }, { 252, 478, 46 }, { 312, 462, 50 }, { 400, 470, 50 }, { 520, 470, 50 }, { 640, 458, 50 }, { 712, 446, 52 }, { 772, 474, 44 }, { 822, 503, 28 } }, .38f, 31);
    const V3 L = norm({ .55f, .75f, .8f }); const float open = 2.05f; auto map = [=](V3 p) { const V3 q = lgTurn(p - V3{ -DW / 2, 0, .108f }, open); LgHit h = { lgFrame(p), LM_FRAME }; h = lgMin(h, lgLeaf(q + V3{ 0, 0, .040f })); h = lgMin(h, { lgHinges(q), LM_KNOB }); return lgMin(h, { sdBox(p - V3{ 0, DH / 2, -.05f }, { DW / 2 + .01f, DH / 2 + .02f, .01f }), LM_PORT }); };
    lgMarch(g, { 1.15f, 1.75f, 5.2f }, { -.30f, 1.02f, 0 }, 930, 512, 296, map, [&](V3 p, V3 n, V3 d, int m, float) {
        if (m == LM_PORT) { V3 q = d * (9 / -d.z); C4 s = lgStars(p.x * 210 + q.x * 90 + 900, 900 - p.y * 210 - q.y * 60, 5); C4 c = mixc(hex(0x3A2F86), hex(0x060820), sat(p.y / 1.7f)); float mx = p.x - .17f, my = p.y - 1.62f, r = hypotf(mx, my), r2 = hypotf(mx + .06f, my - .035f); c = mixc(c, hex(0xFFF3C4), smooth(.137f, .131f, r) * smooth(.125f, .131f, r2)); return addc(C4{ sat(c.r + s.r), sat(c.g + s.g), sat(c.b + s.b), 1 }, 0); }
        C4 b = m == LM_KNOB ? hex(0xE8B23C) : m == LM_LEAF ? hex(0x2E6FB0) : hex(0xF6F2E6); float sh = lgShade(map, p + n * .004f, L, 5, 14), nl = std::max(0.f, dot(n, L)) * sh, ao = lgAo(map, p, n); V3 r = d - n * (2 * dot(d, n)); float s = powf(std::max(0.f, dot(r, L)), m == LM_KNOB ? 30.f : 60.f) * sh; C4 a = mixc(hex(0x8294B4), hex(0xCFE2F4), n.y * .5f + .5f); return C4{ b.r * (a.r * .52f * ao + nl * .72f) + s * .6f, b.g * (a.g * .52f * ao + nl * .70f) + s * .6f, b.b * (a.b * .54f * ao + nl * .62f) + s * .5f, 1 }; }, [](V3) { return C4{ 0, 0, 0, 0 }; }, 12);
    // the cloud it stands in: the lower end of the frame and of the door are inside
    lgBank(g, { { 212, 526, 30 }, { 272, 506, 46 }, { 348, 482, 64 }, { 424, 492, 54 }, { 498, 484, 58 }, { 572, 492, 54 }, { 654, 476, 68 }, { 738, 504, 48 }, { 800, 525, 30 },
        { 330, 526, 38 }, { 420, 530, 36 }, { 510, 530, 38 }, { 600, 530, 36 }, { 680, 526, 38 } }, 0, 47);
    LgName t = lgName("timesbold", "times", 658, 104, 18, -2); for (auto* q : { &t.a, &t.b }) { g.soft(*q, 3, 5, 6, 0x183C70, .55f); g.ink(*q, 0xFFFFFF); } g.ink(lgText("Please wait while we open.", "timesitalic", 512, 712, 24), 0x1C3E74);
}

// It is painted once, on threads of its own, while the BIOS is still counting memory.
static std::vector<C4> g_bootPic; static std::atomic<bool> g_bootOk{ false }; static double g_bootMs = 0;
static void bootPaint() { std::thread([] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); const double t = nowMs(); { LG g; lgPaint(g); g_bootPic = std::move(g.p); } g_bootMs = nowMs() - t; g_bootOk = true; }).detach(); }
static void bootShow() {   // the picture, and along the bottom edge the band of light that says it is still thinking
    static std::vector<u32> fit; if (fit.size() != g_scr.size()) fit = LG::shrink(g_bootPic, SW, SH); g_scr = fit; for (int x = 0; x < SW; x += 4) { const float u = (float)fmod(x * 2. / SW - g_now / 1600 + 1e6, 1.); fillB(x, SH - 14, 4, 14, mixu(0x1C3E74, 0xD8EEFA, .5f - .5f * cosf(u * TAU))); }
}
