#pragma once
// The clouds of theme 1, part of sky.h. Painted the way goochie's pictures are: no shaded balls, but one dark mass whose lobes
// all have the same flat tone, so that they grow together. What shows a lobe is only the light on the side that faces the moon:
// a bright edge with small scallops, flicked strokes running inward from it, and fainter arcs of the same kind nested inside.
// Hard steps between few tones, no dither.
struct Lobe { float x, y, r, rim, z = 0; };

// lx, ly: where the light is. flat: height to width. wide: how deep the light reaches. inside: only strokes, no body, for the nested arcs
static void lobe(Strip& s, float cx, float cy, float r, float flat, float lx, float ly, float body, float rim, float wide, bool inside, uint32_t& q) {
    const int N = 720; static float edge[N + 1], rag[N + 1], rag2[N + 1]; float wid[64], amp[64], sum = 0; int n = 0;
    while (sum < TAU && n < 64) { wid[n] = frange(q, .55f, 1.5f) * (2.6f + r * .26f) / r; amp[n] = wid[n] * frange(q, .16f, .34f); sum += wid[n++]; }   // the scallops: uneven bumps with a notch between them
    float p1 = frand(q) * TAU, p2 = frand(q) * TAU, sd = frand(q) * 500, at = 0, swirl = frange(q, -1.1f, 1.1f); int k = 0;
    for (int i = 0; i <= N; i++) {
        float a = (float)i / N * sum; while (k < n - 1 && a > at + wid[k]) at += wid[k++]; float t = tclamp((a - at) / wid[k] * 2 - 1, -1.f, 1.f), b = a / sum * TAU;
        edge[i] = r * (.90f + amp[k] * sqrtf(1 - t * t) + .07f * sinf(b * 2 + p1) + .06f * sinf(b * 3 + p2));
        rag[i] = vnoise(b * (1.2f + r * .05f), sd, 801) * .74f + vnoise(b * (2.5f + r * .22f), sd + 9, 802) * .26f; rag2[i] = vnoise(b * (2 + r * .10f), sd + 30, 803);
    }
    int R = (int)(r * 1.4f) + 2;
    for (int j = -(int)(R * flat) - 1; j <= (int)(R * flat) + 1; j++) for (int i = -R; i <= R; i++) {
        float dx = (float)i, dy = j / flat, d = sqrtf(dx * dx + dy * dy) + .001f, u = dx * lx + dy * ly, v = dx * -ly + dy * lx, a = (atan2f(v, u) / TAU + .5f) * N, e = edge[(int)a], lit = u / d;   // the table starts on the side away from the light
        int x = (int)floorf(cx) + i, y = (int)floorf(cy) + j;
        if (d > e) { if (!inside && d < e + 1.3f + r * .05f && lit > .2f && rim > body + 2) { int o = s.get(x, y); if (o != 255 && o > body) s.set(x, y, (int)tmax(body, o - 2.f)); } continue; }   // a crease behind it
        float in = e - d, w = r * wide * smooth01(-.30f, .75f, lit); int c = tclamp((int)(a + in / r * swirl * (N / TAU)), 0, N); w *= tmax(0.f, rag[c] * 1.9f - .12f);
        float o = body; if (w > .7f) { if (in < w * .58f) o = rim - (lit < .40f ? 1.4f : 0); else if (in < w) o = body + (rim - body) * .55f; else if (in < w * (1.1f + .9f * rag2[c])) o = body + (rim - body) * .25f; }
        if (inside && o <= body + .01f) continue; s.set(x, y, tclamp((int)floorf(o + .5f), 0, 8));
    }
}
static void paintLobe(Strip& s, const Lobe& c, float flat, float lx, float ly, float body, float wide, uint32_t& q) {
    lobe(s, c.x, c.y, c.r, flat, lx, ly, body, c.rim, wide, false, q); if (c.r < 13) return;
    int n = 2 + (int)(c.r / 13); for (int i = 0; i < n; i++) { float r = c.r * frange(q, .24f, .46f), u = c.r * frange(q, -.35f, .38f), v = c.r * frange(q, -.62f, .62f); if (sqrtf(u * u + v * v) + r * 1.1f > c.r * .92f) continue; lobe(s, c.x + u * lx - v * ly, c.y + (u * ly + v * lx) * flat, r, flat, lx, ly, body, body + (c.rim - body) * frange(q, .45f, .85f), wide * 1.1f, true, q); }
}
static uint32_t cloudSeed(uint32_t q) { for (int i = 0; i < 6; i++) xrand(q); return q; }
static float aroundSky(float a, float b) { float d = fabsf(a - b); d = fmodf(d, (float)SKP); return tmin(d, SKP - d); }

// A bank: a few great towers that lean and bulge, and low heaps that tie them together. Small lobes at the top, big ones below.
// tall: how much of h the highest towers fill; body, rim: its tones; foot: how much paler it gets at the bottom, where the haze is
static void makeBank(Strip& s, int h, int towers, float tall, float r0, float r1, float body, float rim, float foot, uint32_t seed) {
    s.init(h + 60); uint32_t q = cloudSeed(seed); std::vector<Lobe> p;   // 60 more rows of foot, for when the picture reaches below it
    auto shade = [&](float x, float y) { float n = vnoise(fmodf(x + SKP, (float)SKP) / 52, y / 40, seed + 5); return n < .40f ? 3.2f : n < .54f ? 1.5f : 0.f; };   // whole stretches of it stay in the dark, others burn
    auto heap = [&](float cx, float ht, float wd, float lean) {
        float ph = frand(q) * 90; int n = (int)(ht * wd / (r1 * r1) * 4.4f);
        for (int i = 0; i < n; i++) {
            float u = (i + frand(q)) / n, half = wd * (.10f + .90f * powf(u, .8f)) * (.70f + .6f * vnoise(u * 5, ph, 811)), v = frange(q, -1, 1), r = (r0 + (r1 - r0) * powf(u, .55f)) * (frand(q) < .4f ? frange(q, .35f, .6f) : frange(q, .75f, 1.3f));
            float x = cx + lean * (1 - u) * ht + v * half, y = tmax(h - ht + u * ht + v * v * half * .45f, r * 1.42f + 3); p.push_back({ x, y, r, rim - 1.8f * u * u - shade(x, y) - (v < -.35f ? 1.2f : 0) });   // the side away from the light is darker
        }
    };
    for (int t = 0; t < towers; t++) {   // each tower with shoulders of its own, like a mountain
        float cx = (t + frange(q, .30f, .70f)) * SKP / towers, ht = h * tall * (t % 2 ? frange(q, .48f, .62f) : frange(q, .84f, .97f)), side = xrand(q) & 1 ? 1.f : -1.f; heap(cx, ht, ht * frange(q, .55f, .70f), frange(q, -.25f, .25f));
        heap(cx + side * ht * frange(q, .34f, .46f), ht * frange(q, .66f, .78f), ht * .48f, frange(q, -.2f, .2f)); heap(cx - side * ht * frange(q, .40f, .58f), ht * frange(q, .42f, .58f), ht * .46f, frange(q, -.2f, .2f));
    }
    for (float x = 0; x < SKP; x += r1 * .5f) for (int k = 0; k < 4; k++) { float X = x + frange(q, 0, r1 * .5f), y = h * .80f + 38 * k + frange(q, -12, 8); p.push_back({ X, y, r1 * frange(q, .5f, 1.15f), rim - 1.4f - .7f * k - shade(X, y) }); }
    std::sort(p.begin(), p.end(), [](const Lobe& a, const Lobe& b) { return a.y < b.y; });
    for (size_t i = p.size(); i-- > 0;) { int hold = 0; for (size_t j = i + 1; j < p.size() && !hold; j++) { float dx = aroundSky(p[i].x, p[j].x), dy = p[j].y - p[i].y, near_ = (p[i].r + p[j].r) * .72f; hold = dx * dx + dy * dy < near_ * near_; } if (!hold && p[i].y < h * .8f) p.erase(p.begin() + i); }   // nothing floats: each rests deep in one further down
    for (auto& c : p) c.z = c.y + c.r * frange(q, -.35f, .95f); std::sort(p.begin(), p.end(), [](const Lobe& a, const Lobe& b) { return a.z < b.z; });   // from the back to the front, not too neatly: else it looks stacked
    for (auto& c : p) { float u = sat(c.y / h), b = body + foot * u * u; c.rim = tmax(c.rim, b + 1.5f); paintLobe(s, c, .92f, .34f, -.94f, b, .42f, q); }
}
// A thin flick of cloud, pointed at both ends
static void wisp(Strip& s, float x, float y, float len, float thick, float bend, int tone) {
    for (int i = 0; i <= (int)len; i++) { float t = i / len, w = thick * powf(sinf(t * PI), .7f) * (.7f + .6f * vnoise((x + i) / 9, y, 821)), yy = y + bend * (t - .5f) * (t - .5f) * 4 + (vnoise((x + i) / 14, y, 822) - .5f) * 3; for (int j = 0; j < (int)(w + .5f); j++) s.set((int)x + i, (int)yy + j, tone); }
}
// A cloud on its own: heaped up in the middle, a flatter base, and drawn out to points on both sides
static void driftCloud(Strip& s, float cx, float base, float len, float ht, float body, float rim, uint32_t& q) {
    std::vector<Lobe> p; float peak = frange(q, -.35f, .35f), ph = frand(q) * 90; int n = (int)(len / 4.2f);
    for (int i = 0; i < n; i++) { float t = (i + frand(q)) / n * 2 - 1, m = t < peak ? (t + 1) / (peak + 1) : (1 - t) / (1 - peak), top = ht * powf(sat(m), 1.25f) * (.55f + .75f * vnoise(t * 4, ph, 831)), r = tmax(2.5f, tmin(ht * .46f, 3 + top * .48f) * frange(q, .5f, 1.25f)), k = frand(q); if (top < 4.5f) continue; p.push_back({ cx + t * len * .5f, base - r * .55f - k * tmax(0.f, top - r), r, rim - 1.8f * (1 - k) }); }
    for (int k = 0; k < 5; k++) { float l = len * frange(q, .25f, .6f); wisp(s, cx + (k & 1 ? 1 : -1) * len * frange(q, .25f, .48f) - l / 2, base - frange(q, -3, 6), l, frange(q, 1.5f, 3.5f), frange(q, -3, 3), (int)(body + (k % 3) * 1.1f + .5f)); }
    std::sort(p.begin(), p.end(), [](const Lobe& a, const Lobe& b) { return a.y < b.y; }); for (auto& c : p) paintLobe(s, c, .78f, .34f, -.94f, body, .40f, q);
}
static void makeClouds() {
    // high up: single clouds in front of the moon
    g_streaks.init(190); uint32_t q = cloudSeed(507); static const float D[9][4] = { { 110, 84, 250, 50 }, { 330, 140, 150, 26 }, { 470, 62, 120, 22 }, { 610, 128, 300, 58 }, { 800, 58, 170, 30 }, { 905, 150, 140, 22 }, { 1010, 100, 230, 46 }, { 1180, 148, 190, 32 }, { 1235, 50, 110, 18 } };
    for (int i = 0; i < 16; i++) wisp(g_streaks, frand(q) * SKP, frange(q, 20, 170), frange(q, 40, 130), frange(q, 1.2f, 2.8f), frange(q, -5, 5), 3 + (int)(xrand(q) % 3));
    for (auto& d : D) driftCloud(g_streaks, d[0], d[1], d[2], d[3], 1.6f, 6.8f, q);
    makeBank(g_bankA, 225, 5, .76f, 9, 25, 2.5f, 6.0f, .9f, 101); makeBank(g_bankB, 250, 4, .97f, 13, 40, 1.0f, 7.6f, .5f, 233);
    // the shelf hangs into the picture from above, black, with the fire of the horizon on its belly
    Strip& s = g_shelf; s.init(120); q = cloudSeed(77); std::vector<Lobe> p;
    for (int i = 0; i < 420; i++) { float x = frand(q) * SKP, k = x * TAU / SKP, len = 30 + 34 * sinf(k * 2 + .6f) + 18 * sinf(k * 5 + 2); if (len < 3) continue; float u = frand(q), r = tclamp(len * .42f, 4.f, 25.f) * (1.15f - .55f * u) * frange(q, .7f, 1.25f); p.push_back({ x, u * len - 8, r, 2.2f + 4.2f * u - (frand(q) < .25f ? 1.5f : 0) }); }
    std::sort(p.begin(), p.end(), [](const Lobe& a, const Lobe& b) { return a.y + a.r * .4f > b.y + b.r * .4f; }); for (auto& c : p) paintLobe(s, c, .80f, .25f, .97f, .7f, .36f, q);
}
