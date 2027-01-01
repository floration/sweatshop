#pragma once
// The third sky of the archipelago: a cavern of ice. Part of sky.h. Daylight falls in through a hole in the back; in front of it
// hang curtains of ice, and everything closer is darker, down to black needles right in front of the viewer. All of it is made of
// upright strokes and chipped planes in flat tones, no smooth shading. Things are frozen in there: insects as long as a house and
// skulls, modeled as solids like those in relics.h. And something walks behind the ice.
static const int ICEX = 268, ICEY = 92, ICEL = 4, ICE_SIZE[ICEL] = { 430, 450, 470, 510 };
static const float ICE_Y[ICEL] = { -40, -58, -75, -110 }, ICE_V[ICEL] = { .17f, .25f, .34f, .48f }, ICE_H[ICEL] = { .07f, .14f, .24f, .42f };   // where a strip starts, how fast it goes up and down, and sideways
static u8 g_iceBack[SBH][SBW]; static Strip g_ice[ICEL]; static int g_iceWhite = 1;
enum { BUG_BEETLE, BUG_MANTIS, BUG_HORNET, BUG_MOTH, BUGS }; static Relief g_bug[BUGS], g_iceSkull; struct Glint { int x, y; }; static std::vector<Glint> g_glint;

// ---- the insects. One unit is about 45 pixels ----
static float bar3(V3 p, std::initializer_list<V3> l, float r0, float r1) { float d = 9; int n = (int)l.size() - 1, i = 0; for (auto a = l.begin(); a + 1 != l.end(); ++a, ++i) d = tmin(d, sdBar(p, *a, *(a + 1), lerpf(r0, r1, i / (float)n), lerpf(r0, r1, (i + 1) / (float)n))); return d; }   // a limb with joints
static float beetleShape(V3 p) {   // a stag beetle from above
    V3 a = { fabsf(p.x), p.y, p.z }; float d = sdEgg(p, { 0, .46f, 0 }, { .47f, .74f, .32f }); d += .014f * sinf(a.x * 34) * sat((p.y + .05f) * 4); if (a.x < .022f && p.y > -.1f) d += .04f;   // wing cases with ribs and a seam
    d = tmin(d, sdEgg(p, { 0, -.34f, .02f }, { .46f, .25f, .27f }) + (a.x < .02f ? .015f : 0)); d = tmin(d, sdEgg(p, { 0, -.66f, .02f }, { .31f, .18f, .19f })); d = tmin(d, sdEgg(a, { .27f, -.70f, .08f }, { .07f, .07f, .07f }));
    float s = p.x < 0 ? .10f : 0; d = tmin(d, bar3(a, { { .15f, -.76f, .05f }, { .40f, -.98f, .08f }, { .44f, -1.28f, .10f }, { .30f, -1.50f, .10f }, { .12f, -1.58f + s, .10f } }, .085f, .03f)); d = tmin(d, bar3(a, { { .43f, -1.18f, .1f }, { .25f, -1.20f, .1f } }, .05f, .015f)); d = tmin(d, bar3(a, { { .36f, -1.44f, .1f }, { .24f, -1.36f, .1f } }, .035f, .012f));   // jaws
    d = tmin(d, bar3(a, { { .28f, -.74f, .1f }, { .62f, -.84f, .12f }, { .76f, -.70f - s, .12f } }, .026f, .05f));
    d = tmin(d, bar3(a, { { .36f, -.36f, .0f }, { .76f, -.52f + s, .16f }, { .92f, -.92f + s, .05f }, { 1.06f, -1.10f + s, 0 } }, .085f, .02f)); d = tmin(d, bar3(a, { { .40f, .08f, 0 }, { .90f, .02f - s, .2f }, { 1.14f, .40f - s, .04f }, { 1.30f, .56f - s, 0 } }, .08f, .02f));
    return tmin(d, bar3(a, { { .38f, .40f, 0 }, { .86f, .56f + s, .2f }, { 1.02f, 1.10f + s, .04f }, { 1.20f, 1.34f + s, 0 } }, .08f, .02f));
}
static float mantisShape(V3 p) {   // from the side, its arms folded
    float d = sdBar(p, { -1.35f, .62f, 0 }, { -.38f, .14f, 0 }, .10f, .20f); d = melt(d, sdEgg(p, { -.85f, .40f, 0 }, { .46f, .24f, .22f }), .12f); { float t = (p.x + p.y * -.5f) * 15; d += .012f * sinf(t); } d = tmin(d, bar3(p, { { -.30f, .0f, .12f }, { -.95f, .24f, .16f }, { -1.58f, .62f, .06f } }, .10f, .03f));   // abdomen and folded wings
    d = tmin(d, bar3(p, { { -.34f, .12f, 0 }, { .05f, -.24f, 0 }, { .44f, -.84f, 0 } }, .13f, .085f)); d = melt(d, sdEgg(p, { .36f, -.66f, 0 }, { .13f, .20f, .12f }), .06f);
    d = tmin(d, sdBar(p, { .50f, -1.06f, 0 }, { .76f, -.84f, .02f }, .13f, .035f)); d = tmin(d, tmin(sdEgg(p, { .42f, -1.14f, .10f }, { .10f, .12f, .10f }), sdEgg(p, { .64f, -1.16f, .06f }, { .10f, .11f, .10f })));   // a three-cornered head
    d = tmin(d, bar3(p, { { .46f, -1.2f, 0 }, { .62f, -1.56f, 0 }, { 1.0f, -1.72f, .05f } }, .022f, .012f)); d = tmin(d, bar3(p, { { .60f, -1.24f, 0 }, { .92f, -1.46f, .1f }, { 1.32f, -1.42f, .1f } }, .022f, .012f));
    for (int k = 0; k < 2; k++) { V3 q = { p.x - k * .17f, p.y + k * .07f, p.z + k * .22f }; float c = bar3(q, { { .38f, -.62f, .1f }, { .74f, -.24f, .16f } }, .075f, .06f); c = tmin(c, sdBar(q, { .74f, -.24f, .16f }, { 1.08f, -.80f, .18f }, .105f, .055f)); c = tmin(c, bar3(q, { { 1.08f, -.80f, .18f }, { 1.02f, -.42f, .20f }, { .90f, -.20f, .20f } }, .05f, .014f));
        for (int i = 0; i < 4; i++) { float t = .2f + i * .2f; V3 a = { lerpf(.74f, 1.08f, t) + .05f, lerpf(-.24f, -.80f, t) + .03f, .18f }; c = tmin(c, sdBar(q, a, a + V3{ .09f, .06f, 0 }, .022f, .006f)); } d = tmin(d, c); }   // and the spines on them
    d = tmin(d, bar3(p, { { -.16f, .02f, .1f }, { .10f, .02f, .3f }, { .42f, .74f, .3f }, { .60f, 1.06f, .3f }, { .74f, 1.08f, .3f } }, .05f, .018f)); d = tmin(d, bar3(p, { { -.26f, .10f, .1f }, { -.66f, -.34f, .35f }, { -.74f, .62f, .35f }, { -.98f, 1.10f, .3f } }, .055f, .018f));
    d = tmin(d, bar3(p, { { -.12f, .0f, -.1f }, { .30f, -.10f, -.2f }, { .16f, .80f, -.2f }, { .26f, 1.08f, -.2f } }, .05f, .018f)); return tmin(d, bar3(p, { { -.30f, .10f, -.1f }, { -1.0f, -.28f, -.2f }, { -1.30f, .86f, -.2f }, { -1.44f, 1.12f, -.2f } }, .05f, .018f));
}
static float hornetShape(V3 p) {   // from the side, the sting under it
    float d = sdEgg(p, { .84f, -.10f, 0 }, { .19f, .27f, .22f }); d = tmin(d, sdEgg(p, { .88f, -.16f, .14f }, { .10f, .17f, .10f })); d = tmin(d, sdBar(p, { .92f, .10f, .05f }, { 1.0f, .24f, .05f }, .06f, .025f)); d = tmin(d, sdEgg(p, { .34f, -.14f, 0 }, { .40f, .35f, .32f })); d = tmin(d, sdBar(p, { .62f, -.12f, 0 }, { .74f, -.12f, 0 }, .08f, .08f));
    d = tmin(d, sdBar(p, { -.02f, -.04f, 0 }, { -.20f, .04f, 0 }, .05f, .05f)); float u = ((p.x + .2f) * -.80f + (p.y - .05f) * .60f); V3 b0 = { -.34f, .12f, 0 }, b1 = { -.84f, .50f, 0 }, b2 = { -.98f, .86f, 0 }; float ab = melt(sdBar(p, b0, b1, .26f, .25f), sdBar(p, b1, b2, .25f, .06f), .06f) + .022f * fabsf(sinf(u * 15)); if (ab < d) { d = ab; if (sinf(u * 15) * cosf(u * 7.5f) > .1f) t_tone = .35f; }
    d = tmin(d, sdBar(p, b2, { -.94f, 1.20f, 0 }, .035f, .004f)); d = tmin(d, bar3(p, { { .96f, -.30f, .05f }, { 1.16f, -.58f, .1f }, { 1.52f, -.44f, .12f } }, .034f, .028f)); d = tmin(d, bar3(p, { { .92f, -.32f, -.05f }, { 1.02f, -.70f, -.1f }, { 1.36f, -.74f, -.1f } }, .034f, .026f));
    auto wing = [&](V3 o, float a, float l, float w) { V3 q = p - o; V3 r = { q.x * cosf(a) + q.y * sinf(a), -q.x * sinf(a) + q.y * cosf(a), q.z }; float e = sdEgg(r, { -l, 0, 0 }, { l, w, .035f }); if (fabsf(sinf(r.y * 24 + r.x * 5)) < .22f || fabsf(r.y) < .025f) e -= .018f; return e; };
    float w = tmin(wing({ .30f, -.42f, .12f }, .56f, .78f, .20f), wing({ .22f, -.36f, .02f }, .20f, .60f, .15f)); if (w < d) { d = w; t_tone = .75f; }
    for (int k = 0; k < 2; k++) { V3 q = { p.x + k * .09f, p.y - k * .04f, p.z + k * .25f }; float l = bar3(q, { { .52f, .12f, .15f }, { .78f, .44f, .22f }, { .62f, .80f, .2f }, { .76f, 1.0f, .2f } }, .06f, .016f); l = tmin(l, bar3(q, { { .36f, .16f, .15f }, { .40f, .60f, .25f }, { .16f, .92f, .2f }, { .26f, 1.16f, .2f } }, .06f, .016f)); l = tmin(l, bar3(q, { { .16f, .12f, .15f }, { -.08f, .54f, .25f }, { -.44f, .96f, .2f }, { -.40f, 1.26f, .2f } }, .065f, .016f)); if (l < d) { d = l; t_tone = 1; } } return d;
}
static float mothShape(V3 p) {   // a death's-head hawkmoth, wings torn
    V3 a = { fabsf(p.x), p.y, p.z }; float d = sdEgg(p, { 0, -.26f, .06f }, { .25f, .34f, .24f }); d = tmin(d, sdEgg(p, { 0, -.62f, .06f }, { .15f, .14f, .14f })); float ab = sdBar(p, { 0, .06f, .03f }, { 0, .88f, .0f }, .22f, .06f) + .02f * fabsf(sinf(p.y * 17)); d = tmin(d, ab); if (ab < .02f && sinf(p.y * 17) > .3f) t_tone = .45f;
    d = tmin(d, bar3(a, { { .07f, -.72f, .06f }, { .30f, -.90f, .08f }, { .56f, -.92f, .08f } }, .022f, .034f));
    auto plate = [&](const float (*v)[2], int n, float z, int id) { float m = -9; for (int i = 0; i < n; i++) { float ex = v[(i + 1) % n][0] - v[i][0], ey = v[(i + 1) % n][1] - v[i][1], l = sqrtf(ex * ex + ey * ey); m = tmax(m, ((a.x - v[i][0]) * ey - (a.y - v[i][1]) * ex) / l); }
        float side = p.x < 0 ? 31.f : 0; m += (vnoise(a.x * 7 + 20 + side, a.y * 7 + 20, 40 + id) - .5f) * .16f; float hole = vnoise(a.x * 4.5f + 50 + side, a.y * 4.5f + 50, 43 + id); if (hole > .80f) m = tmax(m, (hole - .80f) * .6f); return tmax(m, fabsf(p.z - z) - .022f); };
    static const float F[5][2] = { { .10f, -.46f }, { 1.50f, -.86f }, { 1.66f, -.72f }, { 1.20f, -.06f }, { .14f, .10f } }, B[5][2] = { { .12f, -.06f }, { .98f, -.04f }, { 1.02f, .22f }, { .72f, .58f }, { .16f, .46f } };
    float f = plate(F, 5, .03f, 0), b = plate(B, 5, -.05f, 1), w = tmin(f, b); if (w < d) { d = w; float r = sqrtf(a.x * a.x + (a.y + .25f) * (a.y + .25f)), vein = fabsf(sinf(atan2f(a.y + .3f, a.x) * 13)); t_tone = vein < .18f ? .25f : sinf(r * 13 + sinf(a.y * 9) * 1.1f) > .15f ? .95f : .48f; }
    else { float e = sdEgg({ a.x, p.y, 0 }, { .085f, -.27f, 0 }, { .055f, .065f, .1f }); if (p.z > .1f && p.y > -.5f && p.y < -.02f && a.x < .17f) t_tone = e < 0 || (a.x < .025f && p.y > -.2f && p.y < -.14f) || (p.y > -.10f && sinf(p.x * 75) > .5f) ? .1f : 1.3f; }   // the skull on its back
    return d;
}

// ---- strokes and planes ----
// chipped ice: every plane is a cell with a tone of its own that falls off across it. cw has to divide SKP. edge: how close the next plane is
static float chip(float x, float y, int cw, int ch, int seed, float& edge) {
    int n = SKP / cw; float u = (x + y * .16f) / cw, v = y / ch; int iu = (int)floorf(u), iv = (int)floorf(v); float a = 9, b = 9, tone = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { u32 h = hash2(((iu + i) % n + n) % n + seed * 97, iv + j + 50); float dx = iu + i + (h & 255) / 255.f - u, dy = iv + j + (h >> 8 & 255) / 255.f - v, d = sqrtf(dx * dx + dy * dy); if (d < a) { b = a; a = d; tone = (h >> 16 & 255) / 255.f - .5f + (dx * .5f + dy * .7f) * .55f; } else if (d < b) b = d; }
    edge = b - a; return tone;
}
// one icicle, or with up a tooth of ice that stands: dark on one side, a bright face, a dark edge
static void icicle(Strip& s, float cx, float y0, float len, float w, float tone, bool up, u32 id) {
    float lean = ((id >> 3 & 15) - 7.5f) * .010f; for (int j = 0; j < (int)len; j++) {
        float t = j / len, hw = w * (powf(1 - t, .72f) * .9f + .1f * (1 - t)); u32 h = hash2((int)(id & 0xFFFF), j / 6); hw *= .84f + (h & 255) / 255.f * .30f; if (up) hw = w * (1 - (float)(j / 7 * 7) / len) * (.75f + (h & 255) / 255.f * .5f); int x0 = (int)floorf(cx + lean * j), y = (int)(up ? y0 - j : y0 + j);
        for (int i = (int)-hw; i <= (int)hw; i++) { float u = hw < 1 ? .1f : i / hw, v = tone + (u < -.55f ? -1.2f : u < -.1f ? .3f : u < .42f ? 1.3f : u < .75f ? 0.f : -1.1f) + t * .9f; if (w > 3 && (hash2((int)(id * 31 & 0xFFFF) + i, j / 11) & 7) < 2) v += (hash2(i, j / 11 + (int)(id & 255)) & 1) ? .9f : -.9f; if (up && j > len - 6) v += 1; s.set(x0 + i, y, tclamp(skyDither(v, x0 + i + SKP, y + 64, .35f), 0, 8)); }
    }
}
// a bundle of them, longest in the middle; the back ones first, and brighter toward the front
static void bundle(Strip& s, float cx, float y0, float R, float L, float tone, bool up, uint32_t& q) {
    for (int pass = 0; pass < 3; pass++) { int n = 2 + (int)(R / 4.5f); for (int k = 0; k < n; k++) { float u = frange(q, -1, 1), env = powf(1 - fabsf(u), .7f), l = L * (env * (1 - pass * .20f) + .10f) * frange(q, .55f, 1.05f), w = tmin(1.6f + R * .17f * frange(q, .4f, 1.f), l * .22f); if (l > 4) icicle(s, cx + u * R, y0, l, w, tone + (pass - 1) * 1.1f, up, xrand(q)); } }
}
static void shard(Strip& s, float x, float y, float a, float len, float w, float tone) {   // a crystal: three faces and a slanted tip
    float c = cosf(a), n = sinf(a); int R = (int)(len + w) + 2; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { float t = i * c + j * n, u = -i * n + j * c; if (t < -4 || t > len) continue; float k = tmin(1.f, (len - t) / (w * 2.2f) + .0f), hw = w * k; u += w * (1 - k) * .4f; if (fabsf(u) > hw) continue; float v = u / tmax(hw, .5f); v = v < -.35f ? tone + 2.2f : v < .30f ? tone + .4f : tone - 1.6f; if (fabsf(u) > hw - .8f) v += 1.3f; if (fabsf(u + hw * .35f) < .6f) v = tone + 3.4f; s.set((int)(x + i), (int)(y + j), tclamp((int)floorf(v + .5f - sat(1 - t / 30) * 1.5f), 0, 9)); }
}
static void frozen(Strip& s, const Relief& r, float cx, float cy, bool flip, float lo, float hi, float clear, float veil) {   // lo, hi: tones of its darkest and brightest places; clear: how much of it shows through the ice
    for (int j = 0; j < r.h; j++) for (int i = 0; i < r.w; i++) { float v = r.at(flip ? r.w - 1 - i : i, j); int x = (int)(cx - r.w / 2 + i), y = (int)(cy - r.h / 2 + j); int was = s.get(x, y); if (was == 255) continue; if (v < 0) { bool near_ = false; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) near_ |= r.at((flip ? r.w - 1 - i : i) + a, j + b) >= 0; if (near_ && lo < 2) s.set(x, y, tmax(0, was - 2)); continue; }
        float fog = veil * .62f * smooth01(clear, clear + .25f, vnoise(x / 13.f, y / 30.f, 77)); s.set(x, y, tclamp(skyDither(lerpf(lerpf(lo, hi, sat(v * 1.25f)), (float)was, fog), x, y, .5f), 0, 9)); }
}
// A block of clear ice with something in it: sides cut by planes, then the thing, then the sheen and cracks that lie in front of it
static void iceBlock(Strip& s, float cx, float foot, float w, float h, float tone, const Relief* in, bool flip, float lo, float hi, uint32_t& q) {
    struct Cut { float nx, ny, d, band, tone; }; std::vector<Cut> cut; static const float A[7] = { 0, .62f, 1.25f, 1.78f, 2.45f, 3.14f, 4.71f }; float cy = foot - h / 2; for (int i = 0; i < 7; i++) { float a = -A[i] + frange(q, -.09f, .09f), nx = cosf(a), ny = sinf(a), d = (fabsf(nx) * w + fabsf(ny) * h) * .5f * (i == 1 || i == 4 ? frange(q, .70f, .84f) : i == 2 || i == 3 ? .97f : 1.f); cut.push_back({ nx, ny, d, frange(q, 5, 13), ny < -.5f ? 2.6f : nx < -.3f ? 1.7f : nx > .3f ? -1.6f : -2.f }); }
    const u32 rough = xrand(q) & 511; auto out = [&](float x, float y, const Cut** c) { float side = (vnoise(y / 17 + 60, (x > 0) * 9.f, 410 + rough) - .5f) * 13 + (vnoise(y / 5 + 60, (x > 0) * 9.f, 411 + rough) - .5f) * 5, lid = (hash2((int)floorf((x + 400) / 7), 412 + rough) & 7) * .9f + (vnoise(x / 24 + 60, 3, 413 + rough) - .5f) * 16; x += x > 0 ? side : -side; y += y < 0 ? -lid : 0; float best = -99; for (auto& k : cut) { float e = (x * k.nx + y * k.ny - k.d); if (c && e > -k.band && e + k.band > best) { best = e + k.band; *c = &k; } if (e > 0) return true; } return false; };
    const int X0 = (int)(-w * .5f) - 12, X1 = (int)(w * .5f) + 12, Y0 = (int)(-h * .5f) - 14, Y1 = (int)(h * .5f); u32 id = xrand(q) & 1023;
    for (int j = Y0; j <= Y1; j++) for (int i = X0; i <= X1; i++) { const Cut* c = 0; if (out((float)i, (float)j, &c)) continue; int x = (int)cx + i, y = (int)cy + j; float edge, k = chip((float)x, (float)y, 40, 60, 9, edge), v = tone + k * .8f - sat((j + h * .1f) / h) * 1.6f; if (c) v += c->tone + (hash2((int)id + i / 5, j / 9) & 3) * .25f; if (out(i * 1.f + (i < 0 ? -1.3f : 1.3f), (float)j, 0) || out((float)i, j - 1.3f, 0)) v = tone + (i < w * .2f ? 3.6f : .8f); s.set(x, y, tclamp(skyDither(v, x, y, .4f), 0, 9)); }
    if (in) frozen(s, *in, cx, cy, flip, lo, hi, .62f, 1);
    for (int j = Y0; j <= Y1; j++) for (int i = X0; i <= X1; i++) { if (out((float)i, (float)j, 0)) continue; int x = (int)cx + i, y = (int)cy + j; float u = i + j * .42f + id; int st = (int)floorf(u / 9); bool sheen = (hash2(st, (int)id) & 15) < 2; if (sheen) s.set(x, y, tmin(8, s.get(x, y) + 1)); }
    for (int k = 0; k < 5; k++) { float x = cx + frange(q, -.45f, .45f) * w, y = cy + (k & 1 ? -.5f : .48f) * h, a = k & 1 ? frange(q, .8f, 2.3f) : -frange(q, .8f, 2.3f); float len = frange(q, .18f, .46f) * h; for (float t = 0; t < len; t++) { if (((int)t) % 7 == 0) a += frange(q, -.55f, .55f); x += cosf(a); y += sinf(a); if (!out(x - cx, y - cy, 0) && xrand(q) % 9) s.set((int)x, (int)y, t < len * .6f ? 8 : 7); } }   // cracks run in from the rim
    for (int k = 0; k < (int)(w * h / 420); k++) { float x = frange(q, -.45f, .45f) * w, y = frange(q, -.45f, .45f) * h; if (!out(x, y, 0)) s.set((int)(cx + x), (int)(cy + y), 8); }   // air bubbles
    for (float t = -.62f; t <= .62f; t += 2 / w) { int x = (int)(cx + t * w), top = (int)(foot - 3 - (1 - t * t * 2.4f) * 7 - (hash2(x / 4, 8) & 3)); for (int i = 0; i < 2; i++) { int low = (int)(top + 13 - t * t * 20 + vnoise((x + i) / 5.f + 90, 2, 414) * 12); for (int y = top; y < low; y++) { int was = s.get(x + i, y), k = skyDither(7.2f - (y - top) * .42f, x + i, y, .5f); if (was == 255 || k > was || y < top + 6) s.set(x + i, y, tclamp(k, 0, 8)); } } }   // snow at its foot
    for (int k = 0; k < (int)(w / 9); k++) { float x = frange(q, -.40f, .40f) * w; int y = Y0; while (y < 0 && out(x, (float)y, 0)) y++; icicle(s, cx + x, cy + y - 2, frange(q, 6, 26) * (k % 4 ? .6f : 1.f), frange(q, 1.5f, 3.2f), tone + 1.6f, false, xrand(q)); }   // what melted ran down the front and froze again
    if (w > 60) g_glint.push_back({ (int)(cx - w * .36f), (int)(cy - h * .40f) });
}

static float iceLine(int l, bool floor_, float x) {   // the upper end of the floor of a strip, and the lower end of its ceiling
    if (floor_) { static const float Y[ICEL] = { 262, 296, 334, 388 }; return Y[l] + crag(x, 128, 300 + l) * 9 + crag(x, 32, 310 + l) * (l == 3 ? 12 : 6) + crag(x, 8, 320 + l) * 3 - fang(x, 64, l == 0 ? 20.f : l == 3 ? 26.f : 9.f, 330 + l); }
    static const float Y[ICEL] = { 92, 78, 84, 112 }; return Y[l] + crag(x, 160, 340 + l) * 17 + crag(x, 40, 350 + l) * 9 + crag(x, 8, 360 + l) * 4 + fang(x, 40, l == 3 ? 30.f : 16.f, 370 + l);
}
struct Pillar { float x, w, waist; }; static const Pillar PILLAR[3][5] = { { { 40, 46, .52f }, { 330, 30, .45f }, { 560, 62, .60f }, { 850, 36, .42f }, { 1090, 54, .55f } }, { { 215, 34, .42f }, { 760, 42, .46f }, { 1e6f, 0, 0 }, { 1e6f, 0, 0 }, { 1e6f, 0, 0 } }, { { 520, 64, .58f }, { 1130, 52, .60f }, { 1e6f, 0, 0 }, { 1e6f, 0, 0 }, { 1e6f, 0, 0 } } };
static bool iceSolid(int l, float x, float y) {
    x = fmodf(x + SKP * 2, (float)SKP); if (y < iceLine(l, false, x) || y > iceLine(l, true, x)) return true; if (l == 3) return false;
    for (auto& p : PILLAR[l]) { float d = x - p.x; if (d > SKP / 2) d -= SKP; if (fabsf(d) > 130) continue; float t = tclamp((y - 90) / (iceLine(l, true, x) - 90), 0.f, 1.f), k = fabsf(t * 2 - 1.1f), hw = p.w * (p.waist + (1 - p.waist) * k * k * 1.25f) + (vnoise(y / 11, p.x, 380 + l) - .5f) * 11 + (vnoise(y / 3.f, p.x, 381) - .5f) * 3; d += (vnoise(y / 40, p.x + 9, 382) - .5f) * 22; if (fabsf(d) < hw) return true; } return false;
}
static void makeIce() {
    static bool made = false; if (made) return; made = true; makeDirt(); makeRelics();
    par(BUGS + 1, [&](int i) {
        static const float R[BUGS] = { 42, 46, 46, 45 }; float r = i < BUGS ? R[i] : 62; t_tone = 1;
        if (i == BUG_BEETLE) g_bug[i] = bake((int)(r * 2.9f), (int)(r * 3.3f), r * 1.45f, r * 1.72f, r, .35f, .2f, .28f, 1, beetleShape); else if (i == BUG_MANTIS) g_bug[i] = bake((int)(r * 3.3f), (int)(r * 3.1f), r * 1.75f, r * 1.85f, r, -.25f, .05f, 0, 1, mantisShape);
        else if (i == BUG_HORNET) g_bug[i] = bake((int)(r * 3.3f), (int)(r * 2.9f), r * 1.65f, r * 1.4f, r, -.35f, .15f, -.1f, 1, hornetShape); else if (i == BUG_MOTH) g_bug[i] = bake((int)(r * 3.5f), (int)(r * 2.2f), r * 1.75f, r * 1.1f, r, .18f, .25f, -.14f, 1, mothShape);
        else { g_iceSkull = bake((int)(r * 2.5f), (int)(r * 3.3f), r * 1.25f, r * 1.3f, r, -.5f, .08f, .10f, 1, [](V3 p) { return skullShape(p, .36f, 4, 1.05f) + (vnoise(p.x * 11 + 40, p.y * 11 + p.z * 9 + 40, 5) - .5f) * .03f; }); }
        sharpen(i < BUGS ? g_bug[i] : g_iceSkull, .55f); });
    // the back wall: the light is cut into upright strokes of uneven length, brightest in the hole itself
    for (int y = 0; y < SBH; y++) for (int x = 0; x < SBW; x++) {
        float yy = y - 30.f; u32 h = hash2((x + (int)(hash2(x / 23, 4) & 3)) / 5, 401), h2 = hash2(x / 2, 402); float dy = yy - ICEY, drop = ((h & 255) / 255.f - .5f) * 54 + ((h2 & 255) / 255.f - .5f) * 18; dy += drop; float dx = x - (float)ICEX, d = sqrtf(dx * dx / (215 * 215.f) + dy * dy / (dy < 0 ? 68 * 68.f : 128 * 128.f)), v = 1.25f + 7.9f * expf(-d * d * 1.5f);
        v += 2.3f * expf(-(yy - 236) * (yy - 236) / 900) * expf(-dx * dx / (330 * 330.f)) + ((h >> 8 & 255) / 255.f - .5f) * .9f * sat(d * 1.6f); float a = atan2f(yy + 60, dx - 30), ray = smooth01(.52f, .60f, vnoise(a * 15 + 30, 2.5f, 403)); if (yy > 20) v += ray * .9f * sat(1.3f - d * .55f);
        int k = tclamp(skyDither(v, x, y, .42f), 0, 9); g_iceBack[y][x] = (u8)k; g_iceWhite += k == 9 && x >= 24 && x < 24 + W;
    }
    for (int l = 0; l < ICEL; l++) {
        Strip& s = g_ice[l]; s.init(ICE_SIZE[l]); static const float BASE[ICEL] = { 2.7f, 2.2f, 1.25f, .35f }, SPREAD[ICEL] = { 2.3f, 2.4f, 1.7f, .9f };
        par(SKP / 64, [&](int part) { for (int x = part * 64; x < part * 64 + 64; x++) for (int y = 0; y < s.h; y++) {
            float X = (float)x; if (!iceSolid(l, X, (float)y)) continue; float e1, e2, v = BASE[l] + chip(X, (float)y, l == 0 ? 10 : 20, l == 0 ? 42 : 74, 20 + l, e1) * SPREAD[l] * 1.15f + chip(X, (float)y, 5, 26, 30 + l, e2) * SPREAD[l] * .6f; if (e1 < .07f && vnoise(X / 15, y / 21.f, 406) > .55f) v += .9f;   // planes that stand upright, and here and there an edge that catches the light
            bool left = !iceSolid(l, X - 1, (float)y), right = !iceSolid(l, X + 1, (float)y), top = !iceSolid(l, X, y - 1.f), low = !iceSolid(l, X, y + 1.f); if (low) v += l < 2 ? 1.4f : .6f; if (left || right) v += l == 3 ? 1.6f : 2.2f;
            float deep = y - iceLine(l, true, X); if (deep > 0 || top) { float snow = l == 3 ? 3.2f : l == 2 ? 5.0f : 6.6f; float q = (snow - v) - tmax(0.f, deep) * (l == 3 ? 1.9f : .42f) + (vnoise(X / 9, y / 3.f, 405) - .5f) * 1.6f; if (q > 0) v += q; }   // snow lies on everything that is level
            s.set(x, y, tclamp(skyDither(v, x, y, .38f), 0, l == 3 ? 4 : 8)); } });
    }
    uint32_t q = 60617; for (int i = 0; i < 6; i++) xrand(q);
    { Strip& s = g_ice[0]; for (int i = 0; i < 26; i++) { float x = i * 49.2f + frange(q, -14, 14); bundle(s, x, iceLine(0, false, fmodf(x + SKP, (float)SKP)) - 8, frange(q, 9, 24), frange(q, 24, 92), 3.6f, false, q); } for (int i = 0; i < 20; i++) { float x = i * 64 + frange(q, -22, 22); bundle(s, x, iceLine(0, true, fmodf(x + SKP, (float)SKP)) + 7, frange(q, 9, 26), frange(q, 16, 62), 4.0f, true, q); } }
    { Strip& s = g_ice[1]; static const float HANG[6][3] = { { 60, 58, 168 }, { 350, 40, 120 }, { 505, 66, 182 }, { 905, 52, 150 }, { 1060, 36, 104 }, { 1195, 48, 138 } };   // the great chandeliers
      for (int i = 0; i < 24; i++) { float x = i * 53.3f + frange(q, -15, 15); bundle(s, x, iceLine(1, false, fmodf(x + SKP, (float)SKP)) - 8, frange(q, 8, 17), frange(q, 18, 60), 4.0f, false, q); } for (auto& h : HANG) { bundle(s, h[0], 66, h[1], h[2], 4.6f, false, q); bundle(s, h[0] + frange(q, -12, 12), 66, h[1] * .55f, h[2] * .72f, 5.9f, false, q); }
      for (int i = 0; i < 13; i++) { float x = i * 98 + frange(q, -20, 20); bundle(s, x, iceLine(1, true, fmodf(x + SKP, (float)SKP)) + 9, frange(q, 16, 38), frange(q, 24, 88), 4.9f, true, q); }
      static const float SH[3][3] = { { 420, -1.15f, 120 }, { 640, -2.0f, 92 }, { 985, -1.25f, 138 } }; for (auto& h : SH) { float y = iceLine(1, true, h[0]) + 8; for (int k = 0; k < 9; k++) shard(s, h[0] + frange(q, -26, 26), y, h[1] + frange(q, -.85f, .85f), frange(q, .18f, .42f) * h[2], frange(q, 3, 7), 4.2f); shard(s, h[0], y + 4, h[1], h[2], h[2] * .12f, 5.0f); g_glint.push_back({ (int)(h[0] + cosf(h[1]) * h[2] * .7f), (int)(y + sinf(h[1]) * h[2] * .7f) }); for (int k = 0; k < 5; k++) shard(s, h[0] + frange(q, -20, 20), y + 5, h[1] + frange(q, -1.1f, 1.1f), frange(q, .14f, .26f) * h[2], frange(q, 3, 5), 5.2f); }
      for (int i = 0; i < 16; i++) { int k = i % SKULLS; float x = i * 80 + frange(q, 0, 60), y = iceLine(1, true, fmodf(x, (float)SKP)) + frange(q, 12, 30); frozen(s, g_skull[k], x, y, i & 1, 1.2f, 6.4f, .70f, 1); } }   // and skulls in the ground ice
    { Strip& s = g_ice[2]; for (int i = 0; i < 22; i++) { float x = i * 58.2f + frange(q, -18, 18); bundle(s, x, iceLine(2, false, fmodf(x + SKP, (float)SKP)) - 8, frange(q, 9, 22), frange(q, 22, 84), 2.5f, false, q); }
      struct Block { float x, w, h; int what; bool flip; }; static const Block B[] = { { 110, 156, 168, BUG_MANTIS, false }, { 350, 172, 128, BUG_MOTH, false }, { 700, 132, 158, BUG_BEETLE, false }, { 905, 168, 226, BUGS, false }, { 1046, 108, 96, -1, true }, { 1235, 160, 142, BUG_HORNET, true } };
      for (auto& b : B) { float foot = iceLine(2, true, b.x) + 7; if (b.what == BUGS) iceBlock(s, b.x, foot, b.w, b.h, 3.5f, &g_iceSkull, b.flip, .2f, 8.2f, q); else if (b.what < 0) iceBlock(s, b.x, foot, b.w, b.h, 4.0f, &g_dead[DEADS - 1], b.flip, .3f, 6.8f, q); else iceBlock(s, b.x, foot, b.w, b.h, 5.3f, &g_bug[b.what], b.flip, 0, 4.0f, q); }
      for (int i = 0; i < 12; i++) { float x = i * 107 + frange(q, 0, 70); bundle(s, x, iceLine(2, true, fmodf(x, (float)SKP)) + 9, frange(q, 9, 20), frange(q, 12, 38), 2.9f, true, q); }
      for (int i = 0; i < 14; i++) { float x = i * 91 + frange(q, 0, 50), y = iceLine(2, true, fmodf(x, (float)SKP)) + frange(q, 2, 12); frozen(s, g_skull[(i * 5 + 3) % SKULLS], x, y, i & 1, .6f, 6.2f, 1, 0); } }   // some have thawed out
    { Strip& s = g_ice[3]; for (int i = 0; i < 30; i++) { float x = i * 42.7f + frange(q, -18, 18); int big = i % 7 == 0; icicle(s, x, iceLine(3, false, fmodf(x + SKP, (float)SKP)) - 6, big ? frange(q, 70, 112) : frange(q, 14, 60), big ? 7.f : frange(q, 2, 4.5f), .2f, false, xrand(q)); } }
}

// ---- what moves ----
// Something with far too many legs walks behind the back wall. Only its shadow comes through, and only where the ice is thin
static void iceShadow(int sx, int sy, float time) {
    float run = fmodf(time, 96.f), x = -190 + run * 13.5f, step = time * 1.7f, y = 168 + sinf(time * .5f) * 4 - sy; if (x > W + 200) return;
    static u8 done[H][W]; memset(done, 0, sizeof done); auto limb = [&](float ax, float ay, float bx, float by, float r0, float r1) { int x0 = tmax(0, (int)(tmin(ax, bx) - r0 - 1)), x1 = tmin(W - 1, (int)(tmax(ax, bx) + r0 + 1)), y0 = tmax(0, (int)(tmin(ay, by) - r0 - 1)), y1 = tmin(H - 1, (int)(tmax(ay, by) + r0 + 1)); float dx = bx - ax, dy = by - ay, l = tmax(.01f, dx * dx + dy * dy);
        for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) { if (done[j][i]) continue; float t = sat(((i - ax) * dx + (j - ay) * dy) / l), ex = ax + dx * t - i, ey = ay + dy * t - j, r = lerpf(r0, r1, t), d = sqrtf(ex * ex + ey * ey); if (d > r + 1.5f || (d > r - .5f && bayer8(i, j) > 30)) continue; done[j][i] = 1; int k = g_iceBack[j + sy][i + sx]; FB[j * W + i] = g_sky[k > 7 ? k - 3 : tmax(0, k - 2)]; } };
    for (int i = 0; i < 9; i++) { float u = i / 8.f, bx = x - i * 17.f, by = y + sinf(step * .6f - i * .7f) * 4 + (i == 0 ? -7 : 0); if (i) limb(bx + 17, y + sinf(step * .6f - (i - 1) * .7f) * 4 + (i == 1 ? -7 : 0), bx, by, 10 - u * 5, 9 - u * 5); if (i > 7 || !i) continue; for (int k = 0; k < 2; k++) { float a = step + i * 1.15f + k * PI, lift = tmax(0.f, sinf(a)) * 15, foot = bx + cosf(a) * 17 + (k ? 9 : -3), knee = bx + cosf(a) * 9 + (i < 4 ? 15 : -15); limb(bx, by, knee, by - 40 - k * 7 - lift * .4f, 2.6f, 1.9f); limb(knee, by - 40 - k * 7 - lift * .4f, foot + (i < 4 ? 20 : -20), y + 72 - lift, 1.9f, .6f); } }
    for (int k = 0; k < 2; k++) { float s = sinf(time * 1.1f + k) * 9; limb(x + 6, y - 9, x + 38, y - 38 + s + k * 14, 1.6f, 1.1f); limb(x + 38, y - 38 + s + k * 14, x + 78, y - 30 + s * 1.7f + k * 22, 1.1f, .5f); } limb(x + 8, y - 4, x + 20, y + 7, 3, .8f); limb(x + 7, y - 2, x + 15, y + 13, 3, .8f);   // feelers and jaws
}
static void iceGlints(double camx, int camy, float time) {   // light that runs over the crystals
    for (size_t i = 0; i < g_glint.size(); i++) { const Glint& g = g_glint[i]; if (i >= 3 && i < g_glint.size() - 0) continue; float t = fmodf(time * .5f + i * 1.37f, 3.1f); if (t > .5f) continue; int L = (int)(sinf(t / .5f * PI) * 7 + .5f), x = (int)floor(posMod(g.x - camx * ICE_H[1], SKP + 0.)), y = (int)floorf(g.y + ICE_Y[1] - camy * ICE_V[1]); if (x > W + 20) x -= SKP; for (int k = -L; k <= L; k++) { pset(x + k, y, g_sky[abs(k) < L / 2 + 1 ? 9 : 7]); pset(x, y + k, g_sky[abs(k) < L / 2 + 1 ? 9 : 7]); } }
}
static void iceDust(double camx, int camy, float time) {   // frost that sinks through the light
    for (int i = 0; i < 90; i++) { u32 h = hash2(i, 707); float par_ = .1f + (h & 7) * .05f, sp = 5 + (h >> 3 & 15) * .9f, fall = fmodf((h >> 8 & 511) + time * sp, 400.f); int x = (int)floor(posMod((h >> 9) % 900 + sinf(time * .35f + i * 1.7f) * 14 + time * 3 - camx * par_, 700.)) - 30, y = (int)floor(posMod(fall - camy * par_, 400.)) - 20; bool big = (h >> 20 & 7) == 0; int c = par_ > .3f ? 8 : par_ > .2f ? 7 : 5; if (((h >> 5) + (int)(time * 3)) % 11 == 0) c = 9; pset(x, y, g_sky[c]); if (big) { pset(x + 1, y, g_sky[c]); pset(x, y + 1, g_sky[c]); } }
}
