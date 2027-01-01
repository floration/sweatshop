#pragma once
// Four more ideas for how a centipede could look, only as a picture ("ideas" in obj\autotest). The ones that were picked are in styles.h.
// Drawn three times as large, and once more in the size they would have in the game.
enum { ID_SCYTHE, ID_RELIQUARY, ID_FROST, ID_GRAVE, IDEAS }; static const char* const IDEA_NAME[IDEAS] = { "Scythe spine", "Reliquary", "Frostbitten", "Gravedigger" };
static const int IDEA_N[IDEAS] = { 10, 9, 10, 8 };
// one segment: c.p is in its own coordinates, x to the head. t: 0 at the neck, 1 at the tail; w: the swing of its legs
static void ideaSegment(Clay& c, int idea, int i, float t, float w, float wf) {
    const float k = 1 - .38f * t * t; const V3 P = c.p;
    switch (idea) {
    case ID_SCYTHE: {   // vertebrae with a pair of scythes
        c.egg({ 0, 0, 0 }, { 3, 3.4f * k, 3.2f * k }, SM_BONE); c.add(sdBox(P, { 2.2f, -.3f, 0 }, { .9f, 4 * k, 3.6f * k }, .7f), SM_BONE); c.bar({ -5, .2f, 0 }, { 5, .2f, 0 }, 1.8f * k, 1.8f * k, SM_LIFE); c.arc({ 0, -2.5f, 0 }, { -1, -7 * k, 0 }, { -5.5f, -9.5f * k, 0 }, 1.5f, .3f, SM_BONE); c.bar({ 0, -1, 2 }, { -2.5f, -3.5f * k, 4.6f }, 1.1f, .5f, SM_BONE);
        for (int s = -1; s <= 1; s += 2) { float q = s > 0 ? w : wf; c.arc({ 0, 1.5f, s * 2.5f }, { 9 + q, 8 * k, s * 4.f }, { -7 + q * 1.5f, 17 * k, s * 2.5f }, 2.1f, .15f, SM_IRON, 2.2f, 7); c.ball({ .5f, 2, s * 3.f }, 1.7f, SM_RUST); } break; }
    case ID_RELIQUARY: {   // bones in brass and thorns, a vial in each
        c.bar({ -4, 0, 0 }, { 4, 0, 0 }, 2.5f * k, 2.5f * k, SM_BONE); c.ball({ 3.6f, -1.6f, 1 }, 2.5f * k, SM_BONE); c.ball({ 3.6f, 1.6f, 1 }, 2.4f * k, SM_BONE); c.ball({ -4, 0, 0 }, 2.9f * k, SM_BONE);
        for (int s = -1; s <= 1; s += 2) c.bar({ s * 2.3f, -3.4f * k, 3 * k }, { s * 2.3f, 3.6f * k, 3 * k }, .8f, .8f, SM_BRASS); c.bar({ -2.3f, -3.6f * k, 3 * k }, { 2.3f, -3.6f * k, 3 * k }, 1.1f, 1.1f, SM_BRASS); c.bar({ -2.3f, 3.8f * k, 3 * k }, { 2.3f, 3.8f * k, 3 * k }, 1.1f, 1.1f, SM_BRASS); c.bar({ 0, -2.2f * k, 3 * k }, { 0, 2.4f * k, 3 * k }, 1.7f, 1.7f, SM_LIFE);
        { float e = 1e9f; V3 o = {}; for (int j = 0; j <= 8; j++) { float a = j * .9f + i, x = -5 + j * 1.25f; V3 v = { x, cosf(a) * 4.3f * k, sinf(a) * 4.3f * k }; if (j) e = tmin(e, sdBar(P, o, v, .6f, .6f)); if (j & 1) c.bar(v, { v.x + 1, v.y * 1.8f, v.z * 1.7f }, .6f, .1f, SM_RUST); o = v; } c.add(e, SM_RUST); } c.arc({ 0, -4 * k, 1 }, { 0, -8 * k, 1 }, { -3.5f, -10.5f * k, 0 }, 1.2f, .2f, SM_BRASS);
        for (int s = -1; s <= 1; s += 2) { float q = s > 0 ? w : wf; V3 kn = { 3 + q * .6f, 8.5f * k, s * 5.f }; c.bar({ 0, 2, s * 2.f }, kn, 1.1f, .9f, SM_BONE); c.ball(kn, 1.5f, SM_BRASS); c.arc(kn, { 4 + q, 12 * k, s * 5.f }, { -1 + q * 1.5f, 15 * k, s * 3.5f }, 1, .2f, SM_BONE); } break; }
    case ID_FROST: {   // broken ice
        V3 q = spun(P, (sr(i, 1) - .5f) * .9f); q = yawed(q, .6f + sr(i, 2)); c.add(sdBox(q, { 0, 0, 0 }, { 4.8f * k, 5 * k, 4.6f * k }, .3f), SM_ICE); q = yawed(spun(P, .8f + sr(i, 3)), .3f); c.add(sdBox(q, { 0, 0, 0 }, { 4.6f * k, 4.2f * k, 4.6f * k }, .2f), SM_ICE);
        for (int j = 0; j < 2; j++) { float a = (sr(i, 4 + j) - .7f) * 1.4f, l = (8 + sr(i, 6 + j) * 6) * k; c.bar({ j * 3.f - 1.5f, -2, j * 2.f - 1 }, { j * 3.f - 1.5f + sinf(a) * l, -2 - cosf(a) * l, j * 2.f - 1 }, 1.9f, .1f, SM_ICE); }
        for (int s = -1; s <= 1; s += 2) { float v = s > 0 ? w : wf; V3 kn = { 3.5f + v * .6f, 7.5f * k, s * 5.5f }; c.bar({ 0, 2, s * 2.f }, kn, 1.5f, 1.3f, SM_ICE); c.bar(kn, { -1 + v * 1.5f, 16 * k, s * 3.5f }, 1.5f, .1f, SM_ICE); } break; }
    default: {   // what lies around on the islands: slabs, roots, arms that end in hands
        const float big = k * (.72f + sr(i, 5) * .62f); V3 q = spun(P, (sr(i, 1) - .6f) * 1.5f); q.y += 6.5f * big; float h = 6.5f * big, r = 3.6f * big, y = q.y, edge = y < 0 ? sqrtf(q.x * q.x + y * y) - r : fabsf(q.x) - r; edge = tmax(edge, y - h); edge = tmax(edge, q.x * (i & 1 ? .8f : -.75f) - y * .7f - (3.6f + sr(i, 3) * 1.4f) * k); float th = 1.6f; if (edge < -.9f && y < 3) th -= .4f; bool cross = (fabsf(q.x) < .55f && y > -2.2f && y < 2.8f) || (fabsf(q.x) < 1.7f && y > -1 && y < .1f); if (cross && edge < -.5f) th -= .8f; c.add(tmax(edge, fabsf(q.z - 1) - th) * .75f, SM_STONE);
        for (int s = 0; s < 3; s++) { V3 o = {}; float e = 1e9f; for (int j = 0; j <= 6; j++) { float a = (i * 6 + j) * .55f + s * 2.1f; V3 v = { 6 - j * 2.f, 1 + cosf(a) * 2.5f * k, sinf(a) * 2.7f * k }; if (j) e = tmin(e, sdBar(P, o, v, 1.5f * k, 1.5f * k)); o = v; } c.add(e, SM_ROOT); }
        for (int s = -1; s <= 1; s += 2) { float v = s > 0 ? w : wf; V3 el = { 4 + v * .7f, 7 * k, s * 5.5f }, wr = { .5f + v * 1.3f, 12.5f * k, s * 4.5f }; c.bar({ -1, 2, s * 2.f }, el, 1.5f, 1, SM_SKIN); c.ball(el, 1.35f, SM_SKIN); c.bar(el, wr, 1.15f, .8f, SM_SKIN); c.egg(wr + V3{ .4f, .8f, 0 }, { 1.6f, 1.2f, 1.5f }, SM_SKIN); for (int f = 0; f < 4; f++) { V3 kn = wr + V3{ 2.6f - f * 1.5f, .9f, s * .8f }, tip = wr + V3{ 4.4f - f * 2.3f, 3.6f * k, s * 1.2f }; c.bar(wr, kn, .6f, .65f, SM_SKIN); c.bar(kn, tip, .6f, .25f, SM_SKIN); } } break; }
    }
}
static void ideaHead(Clay& c, int idea) {
    const float R = 9; const V3 at = { 7, -3.5f, 0 };
    switch (idea) {
    case ID_SCYTHE:   // a horse
        c.egg({ 3, -3.5f, 0 }, { 6, 5, 4.2f }, SM_BONE); c.d = melt(c.d, sdBar(c.p, { 5, -3.5f, 0 }, { 22, 4.5f, 0 }, 4, 2.3f), 3); c.d = melt(c.d, sdBar(c.p, { 2, -1, 2.6f }, { 12, 2.5f, 2.6f }, 1.2f, .9f), 1.2f); { V3 q = spun(c.p - V3{ 7.2f, -4.1f, 4 }, .45f); c.cut(sdEgg(q, { 0, 0, 0 }, { 3, 1.7f, 2.6f }), SM_DARK); } c.cut(sdEgg(c.p, { 12, 3.6f, 3.4f }, { 4, 1, 1.6f }), SM_DARK); c.cut(sdEgg(c.p, { 19.5f, 1.4f, 2 }, { 3.2f, 1.1f, 2.4f }), SM_DARK); c.ball({ 7.9f, -3.8f, 2.2f }, .85f, SM_LIFE);
        c.arc({ 1, 1, 2.5f }, { 1, 9, 2.5f }, { 8, 8.5f, 2.3f }, 1.9f, 1.3f, SM_BONE); c.bar({ 8, 8.5f, 2.3f }, { 21, 11.5f, 1 }, 1.4f, .9f, SM_BONE); for (int i = 0; i < 6; i++) { float x = 11.f + i * 1.9f, y = 1.3f + (x - 5) * .47f; c.bar({ x, y + .8f, 1.7f }, { x + .2f, y + 2.7f, 1.7f }, .85f, .6f, SM_BONE); c.bar({ x, 8.3f + i * .45f, 1.8f }, { x, 6.8f + i * .5f, 1.8f }, .7f, .5f, SM_BONE); } c.arc({ 1, -7, 1 }, { -2, -13, 1 }, { -10, -14, 0 }, 1.5f, .2f, SM_IRON, 1.7f); break;
    case ID_RELIQUARY: { skullHead(c, at, R, 1.0f, .10f, 5, SM_BONE, 1); V3 o = { 3, -5, -4 }; for (int i = 0; i < 13; i++) { float a = -PI * .5f + (i - 6) * .36f; if (i == 9) continue; V3 u = { cosf(a), sinf(a), 0 }; float l = i & 1 ? 15.5f : 18.5f; c.bar(o + u * 9, o + u * l, 1, .15f, SM_IRON); } { V3 q = c.p - o; float r = sqrtf(q.x * q.x + q.y * q.y) - 12, e = sqrtf(r * r + q.z * q.z) - .95f; if (!(q.x > 7 && q.y > -5)) c.add(e, SM_BRASS); } for (int i = 0; i < 4; i++) { float x = 3.f + i * 3; c.bar({ x, -9.6f + i * .7f, 4.6f }, { x + 3, -8.9f + i * .7f, 4.6f - i * .3f }, 1, 1, SM_BRASS); c.bar({ x + 1, -9.5f + i * .7f, 4.6f }, { x + 1.4f, -13.5f + i * .7f, 5 }, .8f, .1f, SM_BRASS); } break; }
    case ID_FROST: skullHead(c, at, R, 1.0f, .25f, 7, SM_ICE, 1); for (int i = 0; i < 5; i++) { float a = -2.75f + i * .34f, l = 10 + sr(i, 31) * 6; c.bar({ 4 + cosf(a) * 4, -6 + sinf(a) * 4, 0 }, { 4 + cosf(a) * (4 + l), -6 + sinf(a) * (4 + l), i % 2 * 2.f - 1 }, 2.3f, .1f, SM_ICE); } for (int i = 0; i < 4; i++) c.bar({ 6.5f + i * 2.4f, 5.5f, 3 }, { 6 + i * 2.4f, 10 + sr(i, 33) * 4, 3 }, 1.1f, .1f, SM_ICE); break;
    default: skullHead(c, at, R, .95f, .36f, 4, SM_BONE, 2); c.arc({ 0, 2, 3 }, { -1, -8, 7 }, { 5, -12.5f, 3 }, 1.1f, .6f, SM_ROOT); c.arc({ 5, -12.5f, 3 }, { 9, -19, 2 }, { 17, -17, 2 }, .8f, .2f, SM_ROOT); c.arc({ 2, -12, -1 }, { 0, -19, -2 }, { 8, -22, -2 }, .9f, .2f, SM_ROOT); c.arc({ 0, 3, 3 }, { 4, 7, 7 }, { 9, 5.5f, 5 }, 1, .4f, SM_ROOT); break;
    }
}
static Clay ideaAt(int idea, V3 p) {
    Clay all; all.p = p; if (p.x > -19) ideaHead(all, idea); float skip = 1e9f; const int n = IDEA_N[idea]; const float step = 80.f / n; auto join = [&](const Clay& c) { if (c.d < all.d) { all.d = c.d; all.m = c.m; } };
    for (int i = 0; i < n; i++) { const float x = -(i + .35f) * step, dx = p.x - x, ax = fabsf(dx) - step * .5f - 9; if (ax > 0) { skip = tmin(skip, ax + 2); continue; } Clay c; c.p = spun({ dx, p.y - 2.6f * sinf(x * .075f), p.z }, atanf(.195f * cosf(x * .075f))); ideaSegment(c, idea, i, i / (n - 1.f), sinf(i * 1.15f) * 2.2f, sinf(i * 1.15f + 2) * 2.2f); join(c); }
    { const float x = -(n - .65f) * step; Clay c; c.p = { p.x - x, p.y - 2.6f * sinf(x * .075f), p.z }; if (c.p.x < 8) { static const int M[IDEAS] = { SM_IRON, SM_BRASS, SM_ICE, SM_ROOT }; for (int s = -1; s <= 1; s += 2) c.arc({ -step * .4f, 0, s * 1.5f }, { -step * .4f - 8, -1.f + s * 3, s * 2.f }, { -step * .4f - 14, 3.f + s * 4.5f, s * 2.f }, 1.4f, .2f, M[idea]); join(c); } }
    if (all.d > skip) all.d = skip; return all;
}
static void drawIdea(int idea, int slot, float k, int X, int Y) {   // k: pixels per unit
    Mold g; look(g, -98, -25, 28, 23, 0, [&](Clay& c) { c = ideaAt(idea, c.p); }); const float R = k / RELIEF; const int w = (int)(g.w * R), h = (int)(g.h * R), SS = 3; std::vector<int> m(w * h);
    par(h, [&](int y) { for (int x = 0; x < w; x++) { float sum = 0; int hit = 0, votes[SMS] = {}; for (int j = 0; j < SS * SS; j++) { const Mold::Pt& q = g.p[tmin(g.h - 1, (int)((y + (j / SS + .5f) / SS) / R)) * g.w + tmin(g.w - 1, (int)((x + (j % SS + .5f) / SS) / R))]; if (!q.m) continue; int t = q.m; float nx = q.nx / 127.f, ny = q.ny / 127.f, nz = q.nz / 127.f; sum += styleLight(t, { nx, ny, nz }, q.ao / 255.f, q.a / 200.f, nx * .62f - ny * .1f + nz * .45f - .25f) * (q.z < -12 ? .55f : 1); hit++; votes[t]++; }
        if (hit * 2 < SS * SS) continue; int b = 1; for (int q = 2; q < SMS; q++) if (votes[q] > votes[b]) b = q; m[y * w + x] = b; pset(X + x, Y + y, styleColor(b, sum / hit + (bayer8(x, y) / 64.f - .5f) * .09f, slot)); } });
}
static void ideaTests() {
    LOG("---- ideas for more centipedes ----"); isleNew(0); static u32 sheet[130 * IDEAS * W]; static const int SLOT[IDEAS] = { 3, 2, 5, 1 }, OTHER[IDEAS] = { 0, 7, 3, 6 };
    for (int s = 0; s < IDEAS; s++) { for (int i = 0; i < W * H; i++) FB[i] = SPIDER_PAL[4]; drawIdea(s, SLOT[s], 2.9f, 0, 100); text(392, 122, IDEA_NAME[s], PURE); drawIdea(s, SLOT[s], 1, 372, 150); drawIdea(s, OTHER[s], 1, 498, 150); paintRest(0); memcpy(&sheet[s * 130 * W], &FB[102 * W], 130 * W * 4); }
    writePNG("test_results/09_ideas.png", 0, 0, W, 130 * IDEAS, 3, sheet, W);
}
