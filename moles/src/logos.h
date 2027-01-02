#pragma once
// Concepts for a title logo, only as pictures ("logos" in obj\autotest): four names in six styles each.
// The letters are blackletter skeletons written with a broad pen (or with blades), bent into shape as a whole word,
// filled into a mask three times as fine as the picture, given a rounded height, and lit like chrome. Palettes are the game's.
struct LV { float x, y; };
struct LGlyph { char ch; float adv; std::vector<std::vector<LV>> st; };
static const float LS = .44f;
static const std::vector<LGlyph>& logoGlyphs() {
    static const std::vector<LGlyph> G = {
        { 'g', .86f, { { { .15f, 1 }, { 0, .85f }, { 0, .20f }, { .26f, .03f }, { LS, .17f } }, { { .15f, 1 }, { LS, .82f }, { LS, -.30f }, { .24f, -.52f }, { -.02f, -.34f } } } },
        { 'r', .62f, { { { -.10f, 1 }, { 0, .88f }, { 0, .12f }, { .10f, 0 } }, { { 0, .78f }, { .17f, .98f }, { .38f, .82f } } } },
        { 'a', .90f, { { { .02f, .86f }, { .16f, 1 }, { LS, .84f }, { LS, .12f }, { LS + .10f, 0 } }, { { LS, .62f }, { 0, .42f }, { 0, .17f }, { .25f, 0 }, { LS, .17f } } } },
        { 'v', .86f, { { { -.10f, 1 }, { 0, .88f }, { 0, .18f }, { .27f, 0 } }, { { LS - .14f, 1.02f }, { LS, .86f }, { LS, .15f }, { .27f, 0 } } } },
        { 'e', .68f, { { { .15f, 1 }, { 0, .85f }, { 0, .18f }, { .27f, 0 }, { .42f, .13f } }, { { .15f, 1 }, { .40f, .84f }, { .40f, .68f }, { 0, .46f } } } },
        { 'c', .66f, { { { .15f, 1 }, { 0, .85f }, { 0, .18f }, { .27f, 0 }, { .42f, .13f } }, { { .15f, 1 }, { .40f, .85f } } } },
        { 'w', 2 * LS + .42f, { { { -.10f, 1 }, { 0, .88f }, { 0, .18f }, { .25f, 0 }, { LS, .20f } }, { { LS - .12f, 1 }, { LS, .88f }, { LS, .18f }, { LS + .25f, 0 } }, { { 2 * LS - .14f, 1.02f }, { 2 * LS, .86f }, { 2 * LS, .15f }, { LS + .25f, 0 } } } },
        { 'l', .42f, { { { -.10f, 1.65f }, { 0, 1.53f }, { 0, .12f }, { .10f, 0 } } } },
        { 'h', .86f, { { { -.10f, 1.65f }, { 0, 1.53f }, { 0, .12f }, { .10f, 0 } }, { { 0, .80f }, { .17f, .99f }, { LS, .82f }, { LS, .10f }, { LS - .14f, -.28f } } } },
        { 'b', .86f, { { { -.10f, 1.65f }, { 0, 1.53f }, { 0, .18f }, { .29f, 0 } }, { { 0, .80f }, { .17f, 1 }, { LS, .82f }, { LS, .15f }, { .29f, 0 } } } },
        { 'o', .86f, { { { .15f, 1 }, { 0, .85f }, { 0, .18f }, { .29f, 0 } }, { { .15f, 1 }, { LS, .82f }, { LS, .15f }, { .29f, 0 } } } },
        { 'd', .86f, { { { .10f, 1.04f }, { 0, .85f }, { 0, .18f }, { .29f, 0 } }, { { -.14f, 1.55f }, { LS, .80f }, { LS, .15f }, { .29f, 0 } } } },
        { 'i', .42f, { { { -.10f, 1 }, { 0, .88f }, { 0, .12f }, { .10f, 0 } }, { { -.05f, 1.40f }, { .07f, 1.28f } } } },
        { 't', .62f, { { { -.04f, 1.30f }, { 0, 1.22f }, { 0, .18f }, { .24f, 0 }, { .38f, .12f } }, { { -.16f, .93f }, { .30f, .93f } } } },
        { 'k', .72f, { { { -.10f, 1.65f }, { 0, 1.53f }, { 0, .12f }, { .10f, 0 } }, { { 0, .55f }, { .28f, .96f }, { .42f, .84f }, { .14f, .56f }, { .38f, .10f }, { .50f, 0 } } } },
    };
    return G;
}
enum { LE_LIQUID, LE_HORIZON, LE_SATIN };
enum { LP_STEEL, LP_BLOOD, LP_BRASS, LP_BONE };
struct LStyle {
    const char* name = "";
    int blade = 0;
    float nib = .26f, nibA = .72f, hair = .035f, round = 0, spike = .2f, jitter = 0;
    float slant = 0, arch = 0, bow = 0, persp = 0, bulge = 0, tall = 1.2f, track = 1, ends = 1;
    float wings = 0, bristle = 0;
    float bevel = .09f; int flat = 0, env = LE_LIQUID, palA = LP_STEEL, palB = -1;
    int extrude = 0, side = -1, rings = 0, glints = 2;
};
static std::vector<u32> logoRamp(int p) {
    std::vector<u32> r;
    if (p == LP_BLOOD) { for (int i = 3; i < 12; i++) r.push_back(SPIDER_PAL[i]); r.push_back(HUE_PAL[0][12]); return r; }
    for (u32 c : METAL[p == LP_BRASS ? 1 : p == LP_BONE ? 2 : 0]) r.push_back(c);
    r.push_back(PURE); return r;
}
struct LPrim { LV a, b, c; float ra, rb; bool tri; };
struct LPic { int w = 0, h = 0; std::vector<u32> px; };

static void logoGeo(std::vector<LPrim>& out, const char* word, const LStyle& s, u32 seed) {
    const auto& G = logoGlyphs(); const int n = (int)strlen(word);
    std::vector<const LGlyph*> gl; std::vector<float> sc, ox; float total = 0;
    for (int i = 0; i < n; i++) {
        const LGlyph* g = &G[0]; for (auto& q : G) if (q.ch == word[i]) g = &q;
        float k = (i == 0 || i == n - 1) ? s.ends : 1; gl.push_back(g); sc.push_back(k); ox.push_back(total); total += g->adv * k * s.track;
    }
    total -= .42f * s.track; const float half = total * .5f;
    auto warp = [&](LV p) {
        float u = p.x / half, y = p.y, x = p.x;
        y = .5f + (y - .5f) * (1 + s.bow * u * u + s.bulge * (1 - u * u));
        y *= s.tall; y += s.arch * (1 - u * u);
        x *= 1 + s.persp * (y / s.tall - .5f);
        x += y * s.slant;
        return LV{ x, -y };
    };
    auto tri = [&](LV a, LV b, LV c) { out.push_back({ warp(a), warp(b), warp(c), 0, 0, true }); };
    auto cap = [&](LV a, LV b, float ra, float rb) { out.push_back({ warp(a), warp(b), { 0, 0 }, ra, rb, false }); };
    auto unit = [](LV a, LV b) { float dx = b.x - a.x, dy = b.y - a.y, l = sqrtf(dx * dx + dy * dy); if (l < 1e-5f) return LV{ 0, 0 }; return LV{ dx / l, dy / l }; };
    const LV h = { cosf(s.nibA) * s.nib * .5f, sinf(s.nibA) * s.nib * .5f };
    std::vector<LV> tips;
    auto stroke = [&](std::vector<LV> P, float k, float maxR) {
        for (auto& p : P) { p.x += (frand(seed) - .5f) * s.jitter; p.y += (frand(seed) - .5f) * s.jitter; }
        const float l0 = s.spike * k * (.35f + .65f * frand(seed)), l1 = s.spike * k * (.35f + .65f * frand(seed));
        if (s.blade) { LV d0 = unit(P[1], P[0]), d1 = unit(P[P.size() - 2], P.back()); P.front() = { P[0].x + d0.x * l0, P[0].y + d0.y * l0 }; P.back() = { P.back().x + d1.x * l1, P.back().y + d1.y * l1 }; }
        std::vector<LV> Q; const int N = 8, m = (int)P.size();
        for (int i = 0; i + 1 < m; i++) for (int j = 0; j < N; j++) {
            float t = j / (float)N; LV a = P[tmax(0, i - 1)], b = P[i], c = P[i + 1], d = P[tmin(m - 1, i + 2)];
            float t2 = t * t, t3 = t2 * t;
            LV cr = { .5f * (2 * b.x + (c.x - a.x) * t + (2 * a.x - 5 * b.x + 4 * c.x - d.x) * t2 + (3 * b.x - a.x - 3 * c.x + d.x) * t3), .5f * (2 * b.y + (c.y - a.y) * t + (2 * a.y - 5 * b.y + 4 * c.y - d.y) * t2 + (3 * b.y - a.y - 3 * c.y + d.y) * t3) };
            LV li = { lerpf(b.x, c.x, t), lerpf(b.y, c.y, t) };
            Q.push_back({ lerpf(li.x, cr.x, s.round), lerpf(li.y, cr.y, s.round) });
        }
        Q.push_back(P.back()); const int q = (int)Q.size();
        if (s.blade) {
            for (int i = 0; i + 1 < q; i++) { float a = i / (float)(q - 1), b = (i + 1) / (float)(q - 1); cap(Q[i], Q[i + 1], maxR * powf(tmax(0.f, sinf(PI * a)), .6f), maxR * powf(tmax(0.f, sinf(PI * b)), .6f)); }
        } else {
            for (int i = 0; i + 1 < q; i++) {
                LV A0 = { Q[i].x - h.x * k, Q[i].y - h.y * k }, B0 = { Q[i].x + h.x * k, Q[i].y + h.y * k }, A1 = { Q[i + 1].x - h.x * k, Q[i + 1].y - h.y * k }, B1 = { Q[i + 1].x + h.x * k, Q[i + 1].y + h.y * k };
                tri(A0, B0, B1); tri(A0, B1, A1); cap(Q[i], Q[i + 1], s.hair * k, s.hair * k);
            }
            LV d0 = unit(Q[1], Q[0]), d1 = unit(Q[q - 2], Q[q - 1]);
            cap(Q[0], { Q[0].x + d0.x * l0, Q[0].y + d0.y * l0 }, s.nib * .26f * k, 0); cap(Q[q - 1], { Q[q - 1].x + d1.x * l1, Q[q - 1].y + d1.y * l1 }, s.nib * .26f * k, 0);
        }
        tips.push_back(Q[0]); tips.push_back(Q[q - 1]);
    };
    for (int i = 0; i < n; i++) for (auto st : gl[i]->st) {
        for (auto& p : st) { p.x = -half + ox[i] + p.x * sc[i]; p.y = .35f + (p.y - .35f) * sc[i]; }
        stroke(st, sc[i], s.nib * .5f * sc[i]);
    }
    if (s.bristle > 0) for (auto& p : tips) {
        float u = p.x / half; u32 key = (u32)(fabsf(u) * 9) * 7919u + 17u + (p.y > .5f ? 3u : 0u) + seed % 5u; float r = frand(key); r = frand(key);
        float fan = u * .95f, len = s.bristle * (.22f + .95f * u * u) * (.45f + r), sg = p.y > .5f ? 1.f : -1.f;
        cap(p, { p.x + sinf(fan) * len, p.y + sg * cosf(fan) * len }, .05f, 0);
    }
    if (s.wings > 0) {
        const float w = s.wings; const bool was = false; (void)was;
        for (int sd = -1; sd <= 1; sd += 2) {
            const float x0 = sd * (half + .05f);
            static const float C[3][4][2] = { { { 0, .95f }, { .7f, 1.3f }, { 1.5f, 1.2f }, { 2.3f, 1.85f } }, { { 0, .05f }, { .8f, -.3f }, { 1.6f, -.15f }, { 2.2f, -.8f } }, { { 0, .5f }, { .5f, .55f }, { .9f, .42f }, { 1.5f, .5f } } };
            for (int c = 0; c < 3; c++) {
                LV o = {}; const int N = 18;
                for (int j = 0; j <= N; j++) {
                    float t = j / (float)N, a = (1 - t) * (1 - t) * (1 - t), b = 3 * t * (1 - t) * (1 - t), cc = 3 * t * t * (1 - t), d = t * t * t;
                    LV v = { x0 + sd * w * (a * C[c][0][0] + b * C[c][1][0] + cc * C[c][2][0] + d * C[c][3][0]), .5f + w * .6f * (a * C[c][0][1] + b * C[c][1][1] + cc * C[c][2][1] + d * C[c][3][1] - .5f) };
                    if (j) cap(o, v, .10f * powf(1 - (j - 1) / (float)N, .8f), .10f * powf(1 - t, .8f));
                    o = v;
                }
            }
        }
        cap({ 0, -.05f }, { 0, -.7f * w }, .07f, 0); cap({ -.12f, -.05f }, { -.3f, -.5f * w }, .05f, 0); cap({ .12f, -.05f }, { .3f, -.5f * w }, .05f, 0);
    }
}

static LPic logoMake(const char* word, const LStyle& s, int bw, int bh) {
    u32 seed = 77; for (const char* c = word; *c; c++) seed = seed * 31 + *c; seed ^= (u32)(s.nib * 1000) * 2654435761u; if (!seed) seed = 1;
    std::vector<LPrim> g; logoGeo(g, word, s, seed);
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    auto grow = [&](LV p, float r) { x0 = tmin(x0, p.x - r); y0 = tmin(y0, p.y - r); x1 = tmax(x1, p.x + r); y1 = tmax(y1, p.y + r); };
    for (auto& p : g) { if (p.tri) { grow(p.a, 0); grow(p.b, 0); grow(p.c, 0); } else { grow(p.a, p.ra); grow(p.b, p.rb); } }
    const int SS = 3, m = 5 + s.extrude + s.rings, HW = bw * SS, HH = bh * SS;
    const float k = tmin((bw - 2 * m) / (x1 - x0), (bh - 2 * m) / (y1 - y0)) * SS, cx = (x0 + x1) * .5f, cy = (y0 + y1) * .5f;
    auto tx = [&](LV p) { return LV{ (p.x - cx) * k + HW * .5f, (p.y - cy) * k + HH * .5f }; };
    std::vector<u8> mask(HW * HH, 0);
    for (auto& p : g) {
        if (p.tri) {
            LV a = tx(p.a), b = tx(p.b), c = tx(p.c); float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y); if (fabsf(area) < 1e-4f) continue; if (area < 0) std::swap(b, c);
            int ax = tmax(0, (int)floorf(tmin(a.x, tmin(b.x, c.x)))), bx = tmin(HW - 1, (int)ceilf(tmax(a.x, tmax(b.x, c.x)))), ay = tmax(0, (int)floorf(tmin(a.y, tmin(b.y, c.y)))), by = tmin(HH - 1, (int)ceilf(tmax(a.y, tmax(b.y, c.y))));
            for (int y = ay; y <= by; y++) for (int x = ax; x <= bx; x++) {
                float px = x + .5f, py = y + .5f;
                float w0 = (c.x - b.x) * (py - b.y) - (c.y - b.y) * (px - b.x), w1 = (a.x - c.x) * (py - c.y) - (a.y - c.y) * (px - c.x), w2 = (b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x);
                if (w0 >= 0 && w1 >= 0 && w2 >= 0) mask[y * HW + x] = 1;
            }
        } else {
            LV a = tx(p.a), b = tx(p.b); float ra = p.ra * k, rb = p.rb * k, R = tmax(ra, rb), dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
            int ax = tmax(0, (int)floorf(tmin(a.x, b.x) - R)), bx = tmin(HW - 1, (int)ceilf(tmax(a.x, b.x) + R)), ay = tmax(0, (int)floorf(tmin(a.y, b.y) - R)), by = tmin(HH - 1, (int)ceilf(tmax(a.y, b.y) + R));
            for (int y = ay; y <= by; y++) for (int x = ax; x <= bx; x++) {
                float px = x + .5f, py = y + .5f, t = l2 > 1e-6f ? sat(((px - a.x) * dx + (py - a.y) * dy) / l2) : 0, r = ra + (rb - ra) * t, ex = px - a.x - dx * t, ey = py - a.y - dy * t;
                if (ex * ex + ey * ey <= r * r) mask[y * HW + x] = 1;
            }
        }
    }
    for (int x = 0; x < HW; x++) mask[x] = mask[(HH - 1) * HW + x] = 0;
    for (int y = 0; y < HH; y++) mask[y * HW] = mask[y * HW + HW - 1] = 0;
    // how far inside every point is
    std::vector<float> d(HW * HH); for (int i = 0; i < HW * HH; i++) d[i] = mask[i] ? 1e6f : 0;
    for (int y = 1; y < HH - 1; y++) for (int x = 1; x < HW - 1; x++) { float& v = d[y * HW + x]; if (v == 0) continue; v = tmin(v, tmin(tmin(d[y * HW + x - 1] + 1, d[(y - 1) * HW + x] + 1), tmin(d[(y - 1) * HW + x - 1] + 1.414f, d[(y - 1) * HW + x + 1] + 1.414f))); }
    for (int y = HH - 2; y > 0; y--) for (int x = HW - 2; x > 0; x--) { float& v = d[y * HW + x]; if (v == 0) continue; v = tmin(v, tmin(tmin(d[y * HW + x + 1] + 1, d[(y + 1) * HW + x] + 1), tmin(d[(y + 1) * HW + x + 1] + 1.414f, d[(y + 1) * HW + x - 1] + 1.414f))); }
    const float Bv = tmax(2.f, s.bevel * k * s.tall);
    std::vector<float> hg(HW * HH), tmp(HW * HH);
    for (int i = 0; i < HW * HH; i++) { float t = sat(d[i] / Bv); hg[i] = (s.flat ? t : sqrtf(1 - (1 - t) * (1 - t))) * Bv; }
    // smoothed, so that the ridge along the middle of a stroke is a round back and not a crease
    const int R = s.flat ? 1 : tmax(1, (int)(Bv * .3f));
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < HH; y++) { float run = 0; for (int x = -R; x < HW; x++) { if (x + R < HW) run += hg[y * HW + x + R]; if (x - R - 1 >= 0) run -= hg[y * HW + x - R - 1]; if (x >= 0) tmp[y * HW + x] = run / (2 * R + 1); } }
        for (int x = 0; x < HW; x++) { float run = 0; for (int y = -R; y < HH; y++) { if (y + R < HH) run += tmp[(y + R) * HW + x]; if (y - R - 1 >= 0) run -= tmp[(y - R - 1) * HW + x]; if (y >= 0) hg[y * HW + x] = run / (2 * R + 1); } }
    }
    int top = HH, bot = 0; for (int y = 0; y < HH; y++) for (int x = 0; x < HW; x++) if (mask[y * HW + x]) { top = tmin(top, y); bot = tmax(bot, y); }
    LPic o; o.w = bw; o.h = bh; o.px.assign(bw * bh, CLEAR); std::vector<float> lum(bw * bh, 0);
    const std::vector<u32> A = logoRamp(s.palA), B = logoRamp(s.palB < 0 ? s.palA : s.palB);
    for (int y = 1; y < bh - 1; y++) for (int x = 1; x < bw - 1; x++) {
        int cnt = 0, low = 0; float sum = 0, ax = 0, ay = 0, az = 0;
        for (int j = 0; j < SS; j++) for (int i = 0; i < SS; i++) {
            const int X = x * SS + i, Y = y * SS + j; if (!mask[Y * HW + X]) continue;
            float gx = (hg[Y * HW + X + 1] - hg[Y * HW + X - 1]) * .5f, gy = (hg[(Y + 1) * HW + X] - hg[(Y - 1) * HW + X]) * .5f, K = 2.2f;
            float l = sqrtf(gx * gx * K * K + gy * gy * K * K + 1); ax += -gx * K / l; ay += -gy * K / l; az += 1 / l; cnt++;
        }
        if (cnt < 3) continue;
        {
            float l = sqrtf(ax * ax + ay * ay + az * az); const float nx = ax / l, ny = ay / l, nz = az / l;
            const float up = -ny, pos = .5f - (y * SS + 1 - top) / (float)tmax(1, bot - top); float q, b;
            if (s.env == LE_HORIZON) {
                q = up * .40f + pos * 1.7f + .03f * sinf(x * .11f);
                b = q > 0 ? (q < .07f ? 1 : lerpf(.86f, .22f, sat((q - .07f) / .75f))) : (q > -.08f ? 0 : lerpf(.16f, .92f, sat((-q - .08f) / .7f)));
                if (nx * -.5f + ny * -.75f + nz * .43f > .93f && nz < .93f) b = 1;
            } else if (s.env == LE_SATIN) {
                float dl = tmax(0.f, nx * -.47f + ny * -.74f + nz * .48f); q = 1;
                b = .16f + .62f * dl + (dl > .95f ? .3f : 0) + pos * .12f; if (nz > .98f) b = (pos > .12f ? .63f : pos > -.2f ? .5f : .38f) + (hash2(x / 3 + y / 5, y / 2) % 7 == 0 ? -.125f : 0);
            } else {
                q = up * .8f - nx * .6f + pos * .4f + .1f * sinf(nx * 3 + x * .07f + y * .04f);
                b = q > .6f ? lerpf(.78f, 1, sat((q - .6f) / .3f)) : q > .25f ? lerpf(.45f, .7f, (q - .25f) / .35f) : q > .05f ? lerpf(.3f, .45f, (q - .05f) / .2f) : q > -.1f ? 0 : q > -.5f ? lerpf(.2f, .5f, (-q - .1f) / .4f) : lerpf(.55f, .95f, sat((-q - .5f) / .4f));
                if (nx * -.5f + ny * -.75f + nz * .43f > .9f && nz < .95f) b = 1;
            }
            sum = b; low = q < 0;
        }
        float v = tmax(sum, s.palA == LP_BLOOD ? .34f : .2f); lum[y * bw + x] = v; const std::vector<u32>& P = low ? B : A;
        o.px[y * bw + x] = ramp(P.data(), (int)P.size(), v, x, y, 5.f);
    }
    // sides, rings, sparks
    std::vector<u32> face = o.px; const u32 BLACK = METAL[0][0];
    const std::vector<u32> SD = logoRamp(s.side < 0 ? LP_STEEL : s.side);
    for (int kx = s.extrude; kx >= 1; kx--) for (int y = 0; y < bh - kx; y++) for (int x = 0; x < bw - kx; x++) if (face[y * bw + x] != CLEAR && face[(y + kx) * bw + x + kx] == CLEAR) o.px[(y + kx) * bw + x + kx] = s.side < 0 || kx == s.extrude ? BLACK : SD[kx * 2 > s.extrude ? 2 : 3];
    for (int r = 0; r < s.rings; r++) {
        std::vector<int> add; for (int y = 1; y < bh - 1; y++) for (int x = 1; x < bw - 1; x++) { if (o.px[y * bw + x] != CLEAR) continue; bool t = false; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) t |= o.px[(y + j) * bw + x + i] != CLEAR; if (t) add.push_back(y * bw + x); }
        for (int i : add) o.px[i] = r == 1 ? METAL[1][5] : BLACK;
    }
    std::vector<LV> got;
    for (int n = 0; n < s.glints; n++) {
        float best = 0; int bx = -1, by = -1; u32 sd = 991 + n * 77 + bw;
        for (int y = 6; y < bh - 6; y++) for (int x = 6; x < bw - 6; x++) {
            if (lum[y * bw + x] < .9f) continue; bool far_ = true; for (auto& p : got) far_ &= fabsf(p.x - x) + fabsf(p.y - y) > bw * .16f; if (!far_) continue;
            float sc = lum[y * bw + x] + (hash2(x + (int)sd, y) & 1023) / 1024.f; if (sc > best) { best = sc; bx = x; by = y; }
        }
        if (bx < 0) break; got.push_back({ (float)bx, (float)by }); const int L = 3 + (n & 1) * 2;
        for (int i = -L; i <= L; i++) { o.px[by * bw + bx + i] = PURE; o.px[(by + i) * bw + bx] = PURE; }
        o.px[(by - 1) * bw + bx - 1] = o.px[(by - 1) * bw + bx + 1] = o.px[(by + 1) * bw + bx - 1] = o.px[(by + 1) * bw + bx + 1] = PURE;
    }
    return o;
}
static void logoDraw(const LPic& p, int x, int y) { for (int j = 0; j < p.h; j++) for (int i = 0; i < p.w; i++) if (p.px[j * p.w + i] != CLEAR) pset(x + i, y + j, p.px[j * p.w + i]); }

enum { LOGO_STYLES = 6 };
static LStyle logoStyle(int i) {
    LStyle s;
    switch (i) {
    case 0: s.name = "Liquid gothic"; s.nib = .27f; s.round = .45f; s.spike = .30f; s.slant = .12f; s.tall = 1.3f; s.track = .95f; s.bevel = .10f; s.extrude = 2; s.glints = 3; break;
    case 1: s.name = "Death metal"; s.nib = .23f; s.round = .25f; s.spike = .42f; s.jitter = .03f; s.tall = 1.45f; s.track = .86f; s.ends = 1.2f; s.bow = .35f; s.wings = .6f; s.bristle = .34f; s.bevel = .08f; s.extrude = 1; s.glints = 2; break;
    case 2: s.name = "Tribal blades"; s.blade = 1; s.nib = .26f; s.round = 1; s.spike = .45f; s.slant = .35f; s.tall = 1.3f; s.track = .9f; s.ends = 1.15f; s.bevel = .09f; s.extrude = 2; s.glints = 3; break;
    case 3: s.name = "Arcade marquee"; s.nib = .30f; s.round = .15f; s.spike = .12f; s.arch = .35f; s.bulge = .3f; s.tall = 1.3f; s.bevel = .06f; s.env = LE_HORIZON; s.palB = LP_BLOOD; s.extrude = 5; s.side = LP_BLOOD; s.rings = 3; s.glints = 5; break;
    case 4: s.name = "Forged brass"; s.nib = .30f; s.spike = .18f; s.tall = 1.15f; s.bevel = .07f; s.flat = 1; s.env = LE_SATIN; s.palA = LP_BRASS; s.extrude = 4; s.side = LP_BRASS; s.glints = 1; break;
    default: s.name = "Thorn crown"; s.nib = .25f; s.round = .6f; s.spike = .5f; s.jitter = .025f; s.bow = .5f; s.persp = .2f; s.tall = 1.4f; s.track = .9f; s.bristle = .2f; s.bevel = .07f; s.palA = LP_BLOOD; s.extrude = 1; s.glints = 2; break;
    }
    return s;
}
static void logoTests() {
    LOG("---- logos ----"); static const char* const NAME[4] = { "gravecrawler", "hellborer", "dirtkiller", "gorecrawler" };
    // one sheet for each name, every logo as large as it would be on the title screen
    const int CW = 540, CH = 156; static std::vector<u32> sheet; sheet.assign(CW * 2 * CH * 3, METAL[0][0]);
    for (int n = 0; n < 4; n++) {
        for (int s = 0; s < LOGO_STYLES; s++) {
            for (u32& c : FB) c = METAL[0][0];
            LPic p = logoMake(NAME[n], logoStyle(s), CW - 8, CH - 8); logoDraw(p, 4, 4); text(5, 5, fmt("%c%d", 'A' + n, s + 1).c_str(), METAL[0][6]);
            for (int y = 0; y < CH; y++) memcpy(&sheet[((s / 2 * CH) + y) * CW * 2 + s % 2 * CW], &FB[y * W], CW * 4);
        }
        writePNG(fmt("test_results/logo_%s.png", NAME[n]).c_str(), 0, 0, CW * 2, CH * 3, 2, sheet.data(), CW * 2);
        if (!n) { writePNG("test_results/logo_close1.png", 60, 0, 250, 156, 5, sheet.data(), CW * 2); writePNG("test_results/logo_close3.png", 80, 156, 250, 156, 5, sheet.data(), CW * 2); writePNG("test_results/logo_close6.png", 640, 312, 250, 156, 5, sheet.data(), CW * 2); }
    }
    makeDirt(); drawSkyC(300, -140, 0, 0, true);
    { LPic p = logoMake(NAME[0], logoStyle(0), 520, 150); logoDraw(p, 60, 20); LPic q = logoMake(NAME[3], logoStyle(3), 520, 160); logoDraw(q, 60, 190); }
    writePNG("test_results/logo_title.png", 0, 0, W, H, 2);
}
