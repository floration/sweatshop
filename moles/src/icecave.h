#pragma once
// The third sky of the archipelago: a cavern of ice. Part of sky.h. Daylight falls in through a hole in the back; in front of it
// hang curtains of ice, and everything closer is darker, down to black needles right in front of the viewer. All of it is made of
// upright strokes and chipped planes in flat tones, no smooth shading. Chains hang from the roof with hooks on them, and on some
// hooks a body or a skull, all under a coat of ice. Three faces as high as a house are cut into the ice like statues, in pain,
// and skulls lie deep in the walls: a pale patch, nothing one can be sure of. And something walks behind the ice.
static const int ICEX = 268, ICEY = 92, ICEL = 4, ICE_SIZE[ICEL] = { 430, 450, 470, 510 };
static const float ICE_Y[ICEL] = { -40, -58, -75, -110 }, ICE_V[ICEL] = { .17f, .25f, .34f, .48f }, ICE_H[ICEL] = { .07f, .14f, .24f, .42f };   // where a strip starts, how fast it goes up and down, and sideways
static u8 g_iceBack[SBH][SBW]; static Strip g_ice[ICEL]; static int g_iceWhite = 1;
enum { STATUES = 3, TORSOS = 2 }; static Relief g_statue[STATUES], g_torso[TORSOS], g_iceSkull; struct Glint { int x, y; }; static std::vector<Glint> g_glint;

// ---- the statues: a face as high as a house, cut from ice the way others are cut from marble. One unit is about 64 pixels ----
// id 0 cries out, 1 bites it back, 2 has given up. The eyes are shut in all of them. Behind each is the block it was cut from
static float faceShape(V3 p, int id) {
    const float open = id == 0 ? .36f : id == 1 ? .06f : .17f; p.x += (vnoise(p.y * 1.1f + 20, id * 3.7f + 5, 9) - .5f) * .08f; V3 a = { fabsf(p.x), p.y, p.z };
    float d = sdEgg(p, { 0, -.30f, -.15f }, { .80f, .92f, .92f }); d = melt(d, sdEgg(p, { 0, .22f, .22f }, { .62f, .80f, .66f }), .25f);
    d = melt(d, sdEgg(p, { 0, .86f + open * .8f, .34f }, { .36f, .27f, .38f }), .22f); d = melt(d, sdBar(a, { .50f, .62f, 0 }, { .22f, .98f + open * .7f, .40f }, .16f, .13f), .18f);   // the chin has dropped
    d = melt(d, sdEgg(a, { .40f, .34f, .58f }, { .22f, .18f, .20f }), .16f); d = carve(d, sdEgg(a, { .45f, .72f, .68f }, { .13f, .25f, .18f }), .16f);   // cheekbones over hollow cheeks
    d = melt(d, sdBar(a, { .09f, -.29f, .86f }, { .50f, -.09f, .64f }, .085f, .075f), .10f);   // the brows are pulled up and together
    d = carve(d, sdEgg(a, { .31f, .05f, .84f }, { .19f, .11f, .16f }), .08f); const float lid = sdEgg(a, { .31f, .07f, .70f }, { .15f, .085f, .12f }); d = melt(d, lid, .03f);
    d = melt(d, sdBar(p, { 0, -.14f, .92f }, { 0, .36f, 1.13f }, .075f, .105f), .08f); d = melt(d, sdEgg(a, { .10f, .40f, 1.0f }, { .085f, .07f, .10f }), .04f);   // a straight nose
    const float my = .72f + open * .45f; d = melt(d, sdBar(a, { 0, .60f, 1.0f }, { .20f, .67f, .86f }, .05f, .04f), .05f); d = melt(d, sdBar(a, { 0, my + open * .55f + .13f, .93f }, { .19f, my + .07f + open * .25f, .82f }, .06f, .045f), .05f);
    const float hole = sdEgg(p, { 0, my, .92f }, { .17f + open * .08f, .05f + open * .5f, .30f }); d = carve(d, hole, .03f);
    if (p.z > .6f) { if (a.x > .035f && a.x < .07f && p.y > -.46f && p.y < -.17f) d += .022f; if (a.x < .46f && p.y > -.66f && p.y < -.40f) d += .010f * sinf(p.y * 40 + a.x * 3);   // furrows
        const float ex = .27f - .16f, ey = .76f - .42f, t = sat(((a.x - .16f) * ex + (p.y - .42f) * ey) / (ex * ex + ey * ey)), fx = a.x - .16f - ex * t, fy = p.y - .42f - ey * t; if (fx * fx + fy * fy < .0009f) d += .024f; }
    d = melt(d, sdBar(p, { 0, .9f, -.15f }, { 0, 2.1f, -.35f }, .46f, .56f), .2f); d = melt(d, sdBar(a, { .48f, .55f, -.05f }, { .10f, 1.95f, .22f }, .09f, .075f), .06f);   // the neck, strained
    const float hair = sat((-.25f - p.y - p.z * .45f) * 4); if (hair > 0) d -= hair * .05f * (.5f + .5f * sinf(atan2f(p.x, p.z) * 9 + p.y * 7 + sinf(p.y * 3 + id) * 2));
    const float s = id == 1 ? -1.f : 1.f; d = tmax(d, -(sdEgg(p, { .78f * s, -.80f, .35f }, { .44f, .40f, .7f }) + (vnoise(p.x * 5 + 9, p.y * 5 + 9, 76 + id) - .5f) * .2f));   // a piece has broken out
    d = tmin(d, sdEgg(p, { -.1f * s, .6f, -.95f }, { 1.32f, 1.9f, .75f }) + (vnoise(p.x * 2.2f + 9 + id * 7, p.y * 2.2f + 9, 77) - .5f) * .5f + (vnoise(p.x * 7 + 3, p.y * 7 + 3, 78) - .5f) * .12f);
    if (hole < .03f) t_tone = .4f; else if (lid < .02f && fabsf(p.y - .10f) < .014f) t_tone = .55f; return d * .85f;
}
// what hangs on a hook: no head, and the arms and legs end where they broke. One unit is about 44 pixels
static float torsoShape(V3 p, int id) {
    const float s = id & 1 ? -1.f : 1.f, L = p.x * s > 0 ? 1.f : 0.f; V3 a = { fabsf(p.x), p.y, p.z };
    float d = sdEgg(p, { 0, -.50f, 0 }, { .66f, .56f, .38f }); d = melt(d, sdBar(a, { .25f, -.90f, 0 }, { .72f, -.82f, -.02f }, .17f, .17f), .14f); d = melt(d, sdBar(p, { 0, -.1f, 0 }, { 0, .55f, .02f }, .44f, .36f), .22f);
    d = melt(d, sdEgg(p, { 0, .82f, 0 }, { .52f, .32f, .34f }), .18f); d = carve(d, sdEgg(p, { 0, .30f, .44f }, { .30f, .36f, .2f }), .2f);   // starved
    const float k = L ? 1.f : .45f; const V3 el = { .80f + .16f * k, -.80f + .78f * k, .04f }; d = melt(d, sdBar(a, { .80f, -.80f, 0 }, el, .15f, .12f), .06f);   // one arm hangs down to its hand, the other ends above the elbow
    if (L) { d = tmin(d, sdBar(a, el, { .93f, .68f, .12f }, .11f, .075f)); d = tmin(d, sdEgg(a, { .92f, .86f, .14f }, { .085f, .17f, .06f })); }
    const float g = L ? .55f : 1.f; d = melt(d, sdBar(a, { .27f, .95f, 0 }, { .27f + .06f * g, .95f + 1.0f * g, .04f }, .22f, .22f - .07f * g), .08f);   // thighs, one down to the knee
    d = melt(d, sdBar(p, { 0, -1.0f, 0 }, { .03f, -1.18f, .10f }, .14f, .13f), .05f);
    if (!id) { d = melt(d, sdEgg(p, { .06f, -1.36f, .24f }, { .25f, .30f, .29f }), .04f); d = melt(d, sdEgg(p, { .07f, -1.14f, .40f }, { .15f, .13f, .14f }), .06f); d = carve(d, sdEgg({ fabsf(p.x - .06f), p.y, p.z }, { .11f, -1.30f, .50f }, { .07f, .06f, .09f }), .02f); }   // its head has sunk on its chest
    if (p.y > -.55f && p.y < .05f && a.x > .18f) d += .012f * sinf(p.y * 30 - a.x * 6);   // ribs
    return (d + (vnoise(p.x * 9 + 40 + id * 5, p.y * 9 + p.z * 7 + 40, 79) - .5f) * .03f) * .85f;
}

#if 0   // the insects that were frozen in here until goochie had them taken out: "too faint, they look like dirt"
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
#endif

// ---- strokes and planes ----
// chipped ice: every plane is a cell with a tone of its own that falls off across it. cw has to divide SKP. edge: how close the next plane is
static float chip(float x, float y, int cw, int ch, int seed, float& edge) {
    int n = SKP / cw; float u = (x + y * .16f) / cw, v = y / ch; int iu = (int)floorf(u), iv = (int)floorf(v); float a = 9, b = 9, tone = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { u32 h = hash2(((iu + i) % n + n) % n + seed * 97, iv + j + 50); float dx = iu + i + (h & 255) / 255.f - u, dy = iv + j + (h >> 8 & 255) / 255.f - v, d = sqrtf(dx * dx + dy * dy); if (d < a) { b = a; a = d; tone = (h >> 16 & 255) / 255.f - .5f + (dx * .5f + dy * .7f) * .55f; } else if (d < b) b = d; }
    edge = b - a; return tone;
}
// one icicle, or with up a tooth of ice that stands: dark on one side, a bright face, a dark edge
static void icicle(Strip& s, float cx, float y0, float len, float w, float tone, bool up, u32 id) {
    float lean = ((id >> 3 & 15) - 7.5f) * .010f; for (int j = 0; j < (int)len; j++) {
        float t = j / len, hw = w * (powf(1 - t, .72f) * .9f + .1f * (1 - t)); u32 h = hash2((int)(id & 0xFFFF), j / 6); hw *= .84f + (h & 255) / 255.f * .30f; if (up) hw = w * (1 - (float)(j / 7 * 7) / len) * (.75f + (h & 255) / 255.f * .5f) + w * .9f * expf(-j / 4.f); int x0 = (int)floorf(cx + lean * j), y = (int)(up ? y0 - j : y0 + j);
        for (int i = (int)-hw; i <= (int)hw; i++) { float u = hw < 1 ? .1f : i / hw, v = tone + (u < -.55f ? -1.2f : u < -.1f ? .3f : u < .42f ? 1.3f : u < .75f ? 0.f : -1.1f) + t * .9f; if (w > 3 && (hash2((int)(id * 31 & 0xFFFF) + i, j / 11) & 7) < 2) v += (hash2(i, j / 11 + (int)(id & 255)) & 1) ? .9f : -.9f; if (up && j > len - 6) v += 1; if (up) { const int g = s.get(x0 + i, (int)y0 + 3); if (g != 255) { const float k = sat(j / tmin(len * .6f, 22.f)); v = lerpf((float)g, v, k * k); } } s.set(x0 + i, y, tclamp(skyDither(v, x0 + i + SKP, y + 64, .35f), 0, 8)); }
    }
}
static float iceLine(int l, bool floor_, float x);
// a bundle of them, longest in the middle; the back ones first, and brighter toward the front
static void bundle(Strip& s, float cx, float y0, float R, float L, float tone, bool up, uint32_t& q) {
    auto rise = [&](float x) { return iceLine((int)(&s - g_ice), true, fmodf(x + SKP, (float)SKP)); };   // those that stand follow the ground
    for (int pass = 0; pass < 3; pass++) { int n = 2 + (int)(R / 4.5f); for (int k = 0; k < n; k++) { float u = frange(q, -1, 1), env = powf(1 - fabsf(u), .7f), l = L * (env * (1 - pass * .20f) + .10f) * frange(q, .55f, 1.05f), w = tmin(1.6f + R * .17f * frange(q, .4f, 1.f), l * .22f); if (l > 4) icicle(s, cx + u * R, up ? y0 + rise(cx + u * R) - rise(cx) : y0, l, w, tone + (pass - 1) * 1.1f, up, xrand(q)); } }
}
static void shard(Strip& s, float x, float y, float a, float len, float w, float tone) {   // a crystal: three faces and a slanted tip
    float c = cosf(a), n = sinf(a); int R = (int)(len + w) + 2; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { float t = i * c + j * n, u = -i * n + j * c; if (t < -4 || t > len) continue; float k = tmin(1.f, (len - t) / (w * 2.2f) + .0f), hw = w * k; u += w * (1 - k) * .4f; if (fabsf(u) > hw) continue; float v = u / tmax(hw, .5f); v = v < -.35f ? tone + 2.2f : v < .30f ? tone + .4f : tone - 1.6f; if (fabsf(u) > hw - .8f) v += 1.3f; if (fabsf(u + hw * .35f) < .6f) v = tone + 3.4f; s.set((int)(x + i), (int)(y + j), tclamp((int)floorf(v + .5f - sat(1 - t / 30) * 1.5f), 0, 9)); }
}
// ---- what hangs in it: chains, hooks and what is left on them, all of it under a coat of ice ----
static inline void iceSet(Strip& s, int x, int y, float v) { s.set(x, y, tclamp(skyDither(v, x + SKP, y + 64, .35f), 0, 8)); }
static inline float iceLit(float nx, float ny) { const float l = -(nx * .56f + ny * .66f); return l > .38f ? 1.3f : l > -.30f ? .15f : -1.1f; }   // three flat tones for something round, lit from the upper left
static void iceBar(Strip& s, float ax, float ay, float bx, float by, float r0, float r1, float tone) {
    const float dx = bx - ax, dy = by - ay, l = tmax(.01f, dx * dx + dy * dy), R = tmax(r0, r1) + 1;
    for (int y = (int)floorf(tmin(ay, by) - R); y <= (int)ceilf(tmax(ay, by) + R); y++) for (int x = (int)floorf(tmin(ax, bx) - R); x <= (int)ceilf(tmax(ax, bx) + R); x++) {
        const float t = sat(((x + .5f - ax) * dx + (y + .5f - ay) * dy) / l), ex = x + .5f - ax - dx * t, ey = y + .5f - ay - dy * t, r = lerpf(r0, r1, t), d = sqrtf(ex * ex + ey * ey); if (d > r) continue; iceSet(s, x, y, tone + (r < 1.3f ? .15f : iceLit(ex / r, ey / r))); }
}
static void iceRing(Strip& s, float cx, float cy, float a, float b, float th, float tone) {   // a link seen flat
    const float ai = a - th, bi = b - th; for (int y = (int)floorf(cy - b - 1); y <= (int)ceilf(cy + b + 1); y++) for (int x = (int)floorf(cx - a - 1); x <= (int)ceilf(cx + a + 1); x++) {
        const float u = x + .5f - cx, v = y + .5f - cy, q = sqrtf(u * u / (a * a) + v * v / (b * b)), qi = sqrtf(u * u / (ai * ai) + v * v / (bi * bi)); if (q > 1 || qi < 1) continue;
        const float l = tmax(.01f, sqrtf(u * u + v * v)), w = 1 - 2 * (1 - q) / tmax(.01f, 1 - q + qi - 1); iceSet(s, x, y, tone + iceLit(u / l * w, v / l * w)); }
}
static void chain(Strip& s, float x, float y0, float y1, float k, float tone, uint32_t& q) {
    const float pitch = 10 * k; const int n = (int)((y1 - y0) / pitch); for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {
        const float cy = y1 - (n - i - .5f) * pitch, lx = x + sinf(i * 1.3f + y1) * .7f; if ((i & 1) != pass) continue; if (pass) iceRing(s, lx, cy, 4.6f * k, 8 * k, 2.1f * k, tone); else iceBar(s, lx, cy - 6.5f * k, lx, cy + 6.5f * k, 1.7f * k, 1.7f * k, tone - .3f);
        if (pass && xrand(q) % 3 == 0) icicle(s, lx + (xrand(q) & 1 ? 3 : -3) * k, cy + 6 * k, frange(q, 5, 17) * k, 1.3f, tone - .2f, false, xrand(q)); }
}
// a hook hung at x, y; dir: which way its point looks. part 0: all of it, 1: only the point, which comes out again on the other side. cx, cy: the middle of its bend
static void hook(Strip& s, float x, float y, float k, float dir, float tone, int part, float& cx, float& cy) {
    const float R = 8 * k; cx = x - dir * R; cy = y + 19 * k; if (!part) { iceRing(s, x, y + 3 * k, 3.6f * k, 4.4f * k, 1.9f * k, tone); iceBar(s, x, y + 6 * k, x, cy, 2.3f * k, 2.3f * k, tone); }
    float px = x, py = cy; for (float a = .1f; a < 3.6f; a += .1f) { const float r = lerpf(2.3f * k, .5f, powf(a / 3.6f, 1.7f)), nx = cx + dir * cosf(a) * R, ny = cy + sinf(a) * R * 1.1f; if (!part || a > 2.5f) iceBar(s, px, py, nx, ny, r, r, tone + (part ? .6f : 0)); px = nx; py = ny; }
}
// something frozen stiff, in the flat tones of the ice: frost on whatever looks up, and icicles under it
// It is made of the same ice as the walls of its strip: the same chipped planes run through it (layer, spread), and its own light and
// dark only shift them a little (soft). No outline, no lump around it. melt: what ends lowest on it (its legs) has run down as ice
// and stands on the floor of the strip, wide at the foot and in the tone of the floor there
static void frozen(Strip& s, const Relief& r, float cx, float cy, float rot, float scale, bool flip, float tone, uint32_t& q, float soft = 1, int layer = -1, float spread = 0, bool melt = false) {
    auto wall = [&](int x, int y) { if (layer < 0) return 0.f; float e; const float X = (float)((x % SKP + SKP) % SKP); return chip(X, (float)y, layer == 0 ? 10 : 20, layer == 0 ? 42 : 74, 20 + layer, e) * spread * .8f + chip(X, (float)y, 5, 26, 30 + layer, e) * spread * .45f; };
    const float c = cosf(rot) / scale, n = sinf(rot) / scale; const int R = (int)((r.w + r.h) * scale * .75f) + 2; auto at = [&](int i, int j) { float u = i * c + j * n, v = -i * n + j * c; if (flip) u = -u; return r.at((int)floorf(u + r.cx), (int)floorf(v + r.cy)); };
    if (melt && layer >= 0) { std::vector<int> low(2 * R + 1, -9999); int deepest = -9999; for (int i = -R; i <= R; i++) { for (int j = R; j >= -R; j--) if (at(i, j) >= 0) { low[i + R] = j; break; } deepest = tmax(deepest, low[i + R]); }
        int la = 9999, lb = -9999; for (int k = -R; k <= R; k++) if (low[k + R] > deepest - 14 * scale) { la = tmin(la, k); lb = tmax(lb, k); }   // from the outside of one leg to the outside of the other it is one foot of ice, with no gap up the middle
        for (int i = -R - 40; i <= R + 40; i++) { int d, gap; if (i >= la && i <= lb) { if (low[i + R] == -9999) continue; d = 0; gap = low[i + R]; } else { d = i < la ? la - i : i - lb; gap = low[(i < la ? la : lb) + R]; } if (d > 40) continue;
            const int x = (int)cx + i, fy = (int)iceLine(layer, true, fmodf(x + SKP * 2.f, (float)SKP)) + 5, from = (int)cy + gap; if (fy <= from) continue; const int top = d ? fy - (int)(tmin(fy - from, 44) * expf(-d / (6 * scale)) * (.7f + .6f * vnoise(x / 5.f, 3, 451))) : from; if (fy - top < 2) continue;
            const int g = s.get(x, fy + 3); for (int y = top; y <= fy + 2; y++) { const float k = sat((y - top) / (float)(fy - top)); float v = tone + wall(x, y); if (g != 255) v = lerpf(v, (float)g, k * k); iceSet(s, x, y, v); } } }
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const float t = at(i, j); if (t < 0) continue; const int x = (int)cx + i, y = (int)cy + j; float v = tone + wall(x, y) + soft * ((t < .09f ? -1 : t < .20f ? 0 : t < .38f ? 1 : 2) - (layer < 0 ? 0 : .5f)); if (layer < 0) { if (at(i, j - 1) < 0 || (at(i, j - 2) < 0 && (hash2(x, y) & 1))) v = tone + 3; else if ((hash2(x / 2 + 9, y / 9) & 7) == 0) v += 1; } else if (at(i, j - 1) < 0 && (hash2(x / 3, 5) & 1)) v += .8f; iceSet(s, x, y, v); }
    for (int i = -R; i <= R; i++) { int low = -9999; for (int j = R; j >= -R; j--) if (at(i, j) >= 0) { low = j; break; } if (low > -9999 && xrand(q) % 6 == 0) icicle(s, cx + i, cy + low, frange(q, 6, 24) * scale, frange(q, 1.2f, 2.4f), tone + .2f, false, xrand(q)); }
}
// A statue is part of the cave: where it is, there is ice (iceSolid), and the planes of that ice are darker and lighter the way its face is
struct Carved { int l; const Relief* r; float x, y, c, n; bool flip; float force; }; static std::vector<Carved> g_carved; static std::vector<float> g_calm[4];   // g_calm: how much calmer the planes are there
static float carvedAt(const Carved& k, float x, float y) {
    float dx = x - k.x; if (dx > SKP / 2) dx -= SKP; else if (dx < -SKP / 2) dx += SKP; const float dy = y - k.y, u = dx * k.c + dy * k.n, v = -dx * k.n + dy * k.c; return k.r->at((int)floorf((k.flip ? -u : u) + k.r->cx), (int)floorf(v + k.r->cy));
}
static float iceHeap(float x) {   // where old ice has slumped against itself: long uneven slopes, no two sides alike
    static const float AT[3][4] = { { 318, 120, 70, 58 }, { 905, 70, 135, 104 }, { 742, 60, 50, 34 } }; float h = 0; for (auto& a : AT) { float d = x - a[0], u = fabsf(d) / (d < 0 ? a[1] : a[2]); if (u < 1) h = tmax(h, a[3] * (1 - u * u * (3 - 2 * u)) * (.72f + .56f * vnoise(x / 19 + 30, a[0], 390))); } return h;
}
static float iceLine(int l, bool floor_, float x) {   // the upper end of the floor of a strip, and the lower end of its ceiling
    if (floor_) { static const float Y[ICEL] = { 262, 296, 334, 388 }; return Y[l] - (l == 2 ? iceHeap(x) : 0) + crag(x, 128, 300 + l) * 9 + crag(x, 32, 310 + l) * (l == 3 ? 12 : 6) + crag(x, 8, 320 + l) * 3 - fang(x, 64, l == 0 ? 20.f : l == 3 ? 26.f : 9.f, 330 + l); }
    static const float Y[ICEL] = { 92, 78, 84, 112 }; const float y = Y[l] + crag(x, 160, 340 + l) * 17 + crag(x, 40, 350 + l) * 9 + crag(x, 8, 360 + l) * 4; if (l != 3) return y + fang(x, 40, 16.f, 370 + l);
    const float m = sat(.5f + .5f * crag(x, 320, 377)); return y + fang(x, 40, 30.f, 373) * (.15f + 1.4f * m * m) + fang(x, 160, 58.f, 378) * (1 - m) + fang(x, 16, 12.f, 379) * m;   // the black edge right in front: here a stretch of small teeth, there one heavy mass, nothing in a row
}
struct Pillar { float x, w, waist; }; static const Pillar PILLAR[3][5] = { { { 40, 46, .52f }, { 330, 30, .45f }, { 560, 62, .60f }, { 850, 36, .42f }, { 1090, 54, .55f } }, { { 215, 52, .66f }, { 760, 58, .70f }, { 1e6f, 0, 0 }, { 1e6f, 0, 0 }, { 1e6f, 0, 0 } }, { { 520, 82, .76f }, { 1130, 66, .74f }, { 1e6f, 0, 0 }, { 1e6f, 0, 0 }, { 1e6f, 0, 0 } } };
static bool iceSolid(int l, float x, float y) {
    x = fmodf(x + SKP * 2, (float)SKP); if (y < iceLine(l, false, x) || y > iceLine(l, true, x)) return true; for (auto& k : g_carved) if (k.l == l && fabsf(y - k.y) < 330 && carvedAt(k, x, y) >= 0) return true; if (l == 3) return false;
    for (auto& p : PILLAR[l]) { float d = x - p.x; if (d > SKP / 2) d -= SKP; if (fabsf(d) > 130) continue; float t = tclamp((y - 90) / (iceLine(l, true, x) - 90), 0.f, 1.f), k = fabsf(t * 2 - 1.1f), hw = p.w * (p.waist + (1 - p.waist) * k * k * 1.25f) + (vnoise(y / 11, p.x, 380 + l) - .5f) * 11 + (vnoise(y / 3.f, p.x, 381) - .5f) * 3; d += (vnoise(y / 40, p.x + 9, 382) - .5f) * 22; if (fabsf(d) < hw) return true; } return false;
}
// ---- what is in the ice ----
// Nothing is drawn on top of anything. A thing only makes the ice around it a little darker or lighter before the strokes and planes
// are put into it, so it has the grain of the wall. Every plane bends the light its own way and breaks the outline, whole parts are
// lost in cloudy ice, and it lies however it happened to freeze. bone: pale, only its hollows are dark. Otherwise it is a shadow.
static std::vector<float> g_inIce[ICEL];
static void hint(int l, const Relief& r, float cx, float cy, float rot, float scale, bool bone, float force, float glow, int blur, int id) {
    auto& m = g_inIce[l]; const int h = ICE_SIZE[l]; float c = cosf(rot) / scale, n = sinf(rot) / scale; const int R = (int)(tmax(r.w, r.h) * .72f * scale) + 14; const int cw = l == 0 ? 10 : 20, ch = l == 0 ? 42 : 74;
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        int x = (int)cx + i, y = (int)cy + j; if (y < 0 || y >= h) continue; float X = (float)((x % SKP + SKP) % SKP), edge, k = chip(X, (float)y, cw, ch, 20 + l, edge), px = i + k * (bone ? 11 : 6), py = j - k * (bone ? 7 : 4); float sum = 0; int in = 0;
        for (int b = -2; b <= 2; b++) for (int a = -2; a <= 2; a++) { float u = px + a * blur * .5f, v = py + b * blur * .5f, t = r.at((int)floorf(u * c + v * n + r.w * .5f), (int)floorf(-u * n + v * c + r.h * .5f)); if (t >= 0) { sum += t; in++; } }
        float far_ = sqrtf((float)(i * i + j * j)) / R, lit = glow * sat(1.1f - far_ * 1.25f) * (.35f + 1.1f * vnoise(X / 26 + 7, y / 44.f, 391 + id)), d = 0;
        if (in) { float cov = in / 25.f, t = sum / in, seen = .12f + .88f * smooth01(.36f, .60f, vnoise(X / 21 + 3, y / 33.f, 420 + id)); d = cov * seen * force * (bone ? tclamp((t - .46f) * 2.6f, -1.25f, .55f) : -(1.05f - t * .5f)); }
        m[y * SKP + (int)X] += d + lit; }
}
static void fillIce() {
    for (int l = 0; l < ICEL; l++) { g_inIce[l].assign(SKP * ICE_SIZE[l], 0); g_calm[l].assign(SKP * ICE_SIZE[l], 0); }
    // the statues: one that stands from the floor to the roof, one far back, and one that fell over and lies in the slumped ice
    auto carved = [](int l, int id, float x, float y, float rot, float scale, bool flip, float force) { g_carved.push_back({ l, &g_statue[id], x, y, cosf(rot) / scale, sinf(rot) / scale, flip, force }); };
    g_carved.clear(); carved(1, 0, 640, 176, -.10f, 1.0f, false, 1.25f); carved(0, 2, 705, 166, .08f, .85f, true, 1.1f); carved(2, 1, 925, 292, 1.32f, 1.15f, false, 1.1f);
    carved(0, 1, 1090, 170, -.06f, .8f, true, 1.0f); carved(1, 2, 300, 180, .15f, 1.0f, false, 1.05f); carved(2, 0, 1130, 200, -.12f, 1.05f, true, 1.0f);   // and three more, each in a pillar or a wall that was there anyway
    for (size_t id = 0; id < g_carved.size(); id++) { const Carved& k = g_carved[id]; const int l = k.l, R = 300; auto& m = g_inIce[l]; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        const int x = (int)k.x + i, y = (int)k.y + j; if (y < 0 || y >= ICE_SIZE[l]) continue; const float t0 = carvedAt(k, (float)x, (float)y); if (t0 < 0) continue; const int X = (x % SKP + SKP) % SKP; float edge; const float p = chip((float)X, (float)y, l == 0 ? 10 : 20, l == 0 ? 42 : 74, 20 + l, edge);
        float t = carvedAt(k, x + p * 3, y - p * 2); if (t < 0) t = t0; const float seen = .45f + .55f * smooth01(.30f, .55f, vnoise(X / 37.f + 3, y / 41.f, 440 + (int)id));   // cloudy ice takes parts of it back
        m[y * SKP + X] += seen * (k.force * tclamp((t - .36f) * 3.4f, -1.5f, 1.7f) + .35f); g_calm[l][y * SKP + X] = .62f * seen; } }
    // skulls on the planes of a wall or deep in a pillar, cut off by its sides, none of them upright
    hint(2, g_iceSkull, 536, 230, .80f, 1.08f, true, 1.55f, 1.1f, 3, 0); hint(2, g_dead[DEADS - 1], 318, 300, -.35f, 1.15f, true, 2.2f, 1.7f, 2, 1); hint(1, g_big[1], 768, 176, -.7f, .95f, true, 1.9f, .9f, 2, 4);
    // and a few skulls that went down with the floor, at any angle
    static const float LOW[9][4] = { { 2, 96, 30, 1.9f }, { 2, 395, 38, -2.4f }, { 2, 668, 26, .9f }, { 2, 1016, 46, -1.3f }, { 2, 1216, 32, 2.8f }, { 1, 128, 24, -.8f }, { 1, 474, 30, 1.5f }, { 1, 912, 26, 2.6f }, { 1, 1046, 36, -1.9f } };
    for (int i = 0; i < 9; i++) { const float* a = LOW[i]; int l = (int)a[0]; hint(l, g_skull[(i * 5 + 3) % SKULLS], a[1], iceLine(l, true, a[1]) + a[2], a[3], 1.1f + (i % 3) * .2f, true, 1.9f, .5f, 1, 10 + i); }
}
static void makeIce() {
    static bool made = false; if (made) return; made = true; makeDirt(); makeRelics();
    par(STATUES + TORSOS + 1, [&](int i) {
        t_tone = 1; static const float TURN[STATUES][3] = { { .45f, -.28f, .12f }, { -.38f, .05f, 0 }, { -.55f, .24f, -.10f } };
        if (i < STATUES) { const float r = 64; g_statue[i] = bake((int)(r * 3.3f), (int)(r * 4.1f), r * 1.65f, r * 1.5f, r, TURN[i][0], TURN[i][1], TURN[i][2], 1, [i](V3 p) { return faceShape(p, i); }); }
        else if (i < STATUES + TORSOS) { const int k = i - STATUES; const float r = 44; g_torso[k] = bake((int)(r * 2.7f), (int)(r * 4.1f), r * 1.35f, r * 1.8f, r, k ? -.5f : .35f, .05f, k ? .10f : -.14f, 1, [k](V3 p) { return torsoShape(p, k); }); sharpen(g_torso[k], .5f); }
        else { const float r = 62; g_iceSkull = bake((int)(r * 2.5f), (int)(r * 3.3f), r * 1.25f, r * 1.3f, r, -.5f, .08f, .10f, 1, [](V3 p) { return skullShape(p, .36f, 4, 1.05f) + (vnoise(p.x * 11 + 40, p.y * 11 + p.z * 9 + 40, 5) - .5f) * .03f; }); sharpen(g_iceSkull, .55f); } });
    // the back wall: the light is cut into upright strokes of uneven length, brightest in the hole itself
    for (int y = 0; y < SBH; y++) for (int x = 0; x < SBW; x++) {
        float yy = y - 30.f; u32 h = hash2((x + (int)(hash2(x / 23, 4) & 3)) / 5, 401), h2 = hash2(x / 2, 402); float dy = yy - ICEY, drop = ((h & 255) / 255.f - .5f) * 54 + ((h2 & 255) / 255.f - .5f) * 18; dy += drop; float dx = x - (float)ICEX, d = sqrtf(dx * dx / (215 * 215.f) + dy * dy / (dy < 0 ? 68 * 68.f : 128 * 128.f)), v = 1.25f + 7.9f * expf(-d * d * 1.5f);
        v += 2.3f * expf(-(yy - 236) * (yy - 236) / 900) * expf(-dx * dx / (330 * 330.f)) + ((h >> 8 & 255) / 255.f - .5f) * .9f * sat(d * 1.6f); float a = atan2f(yy + 60, dx - 30), ray = smooth01(.52f, .60f, vnoise(a * 15 + 30, 2.5f, 403)); if (yy > 20) v += ray * .9f * sat(1.3f - d * .55f);
        int k = tclamp(skyDither(v, x, y, .42f), 0, 9); g_iceBack[y][x] = (u8)k; g_iceWhite += k == 9 && x >= 24 && x < 24 + W;
    }
    fillIce();
    for (int l = 0; l < ICEL; l++) {
        Strip& s = g_ice[l]; s.init(ICE_SIZE[l]); static const float BASE[ICEL] = { 2.7f, 2.2f, 1.25f, .35f }, SPREAD[ICEL] = { 2.3f, 2.4f, 1.7f, .9f };
        par(SKP / 64, [&](int part) { for (int x = part * 64; x < part * 64 + 64; x++) for (int y = 0; y < s.h; y++) {
            float X = (float)x; if (!iceSolid(l, X, (float)y)) continue; const float still = g_calm[l][y * SKP + x]; float e1, e2, v = BASE[l] + chip(X, (float)y, l == 0 ? 10 : 20, l == 0 ? 42 : 74, 20 + l, e1) * SPREAD[l] * 1.15f * (1 - still) + chip(X, (float)y, 5, 26, 30 + l, e2) * SPREAD[l] * .6f * (1 - still * .5f); if (e1 < .07f && vnoise(X / 15, y / 21.f, 406) > .55f) v += .9f; v += g_inIce[l][y * SKP + x];   // planes that stand upright, and here and there an edge that catches the light
            bool left = !iceSolid(l, X - 1, (float)y), right = !iceSolid(l, X + 1, (float)y), top = !iceSolid(l, X, y - 1.f), low = !iceSolid(l, X, y + 1.f); if (low) v += l < 2 ? 1.4f : .6f; if (left || right) v += l == 3 ? 1.6f : 2.2f;
            float deep = y - iceLine(l, true, X); if (deep > 0 || top) { float snow = l == 3 ? 3.2f : l == 2 ? 5.0f : 6.6f; float q = (snow - v) - tmax(0.f, deep) * (l == 3 ? 1.9f : .42f) + (vnoise(X / 9, y / 3.f, 405) - .5f) * 1.6f; if (q > 0) v += q; }   // snow lies on everything that is level
            s.set(x, y, tclamp(skyDither(v, x, y, .38f), 0, l == 3 ? 4 : 8)); } });
    }
    for (auto& v : g_calm) std::vector<float>().swap(v);
    // chains from the roof, each as long as it happens to be: layer, where, how far down, size, and what is on it: 0 a bare hook, 1 and 4 a body, 2 a skull, 3 nothing, it tore
    { static const float CH[14][5] = { { 0, 215, 150, .9f, 1 }, { 0, 238, 112, .8f, 0 }, { 0, 470, 168, .9f, 2 }, { 0, 930, 156, 1.0f, 4 }, { 0, 1012, 104, .8f, 3 }, { 0, 1203, 176, .9f, 2 }, { 1, 150, 158, 1.2f, 1 }, { 1, 174, 108, 1.0f, 0 },
        { 1, 452, 176, 1.1f, 2 }, { 1, 806, 150, 1.3f, 4 }, { 1, 842, 100, .9f, 3 }, { 1, 1004, 190, 1.0f, 0 }, { 2, 250, 150, 1.7f, 4 }, { 2, 700, 176, 1.5f, 0 } };
      static const float TONE[3] = { 3, 3, 1 }, SOLID[3] = { 2.9f, 2.4f, 1.35f }, WIDE[3] = { 2.3f, 2.4f, 1.7f }; uint32_t c = 9001; for (int i = 0; i < 5; i++) xrand(c);
      for (auto& h : CH) { const int l = (int)h[0], what = (int)h[4]; Strip& s = g_ice[l]; const float x = h[1], k = h[3], tone = TONE[l], dir = xrand(c) & 1 ? 1.f : -1.f; chain(s, x, 20, h[2], k, tone, c); if (what == 3) continue;
          float cx, cy; hook(s, x, h[2], k, dir, tone, 0, cx, cy); const float low = cy + 8.8f * k; if (!what) continue;
          if (what == 2) frozen(s, g_big[(int)x % BIGS], cx + dir * 4 * k, low + 2 * k, frange(c, -.5f, .5f) + dir * .5f, k * .62f, dir < 0, SOLID[l], c, .55f, l, WIDE[l]); else frozen(s, g_torso[what == 4], cx, low + 17 * k, frange(c, -.12f, .12f), k * .6f, false, SOLID[l], c, .6f, l, WIDE[l], true);
          hook(s, x, h[2], k, dir, tone, 1, cx, cy); } }
    uint32_t q = 60617; for (int i = 0; i < 6; i++) xrand(q);
    { Strip& s = g_ice[0]; for (int i = 0; i < 26; i++) { float x = i * 49.2f + frange(q, -14, 14); bundle(s, x, iceLine(0, false, fmodf(x + SKP, (float)SKP)) - 8, frange(q, 9, 24), frange(q, 24, 92), 3.6f, false, q); } for (int i = 0; i < 20; i++) { float x = i * 64 + frange(q, -22, 22); bundle(s, x, iceLine(0, true, fmodf(x + SKP, (float)SKP)) + 7, frange(q, 9, 26), frange(q, 16, 62), 3.2f, true, q); } }
    { Strip& s = g_ice[1]; static const float HANG[6][3] = { { 60, 58, 168 }, { 350, 40, 120 }, { 505, 66, 182 }, { 905, 52, 150 }, { 1060, 36, 104 }, { 1195, 48, 138 } };   // the great chandeliers
      for (int i = 0; i < 24; i++) { float x = i * 53.3f + frange(q, -15, 15); bundle(s, x, iceLine(1, false, fmodf(x + SKP, (float)SKP)) - 8, frange(q, 8, 17), frange(q, 18, 60), 4.0f, false, q); } for (auto& h : HANG) { bundle(s, h[0], 66, h[1], h[2], 4.6f, false, q); bundle(s, h[0] + frange(q, -12, 12), 66, h[1] * .55f, h[2] * .72f, 5.9f, false, q); }
      for (int i = 0; i < 13; i++) { float x = i * 98 + frange(q, -20, 20); bundle(s, x, iceLine(1, true, fmodf(x + SKP, (float)SKP)) + 9, frange(q, 16, 38), frange(q, 24, 88), 3.9f, true, q); }
      static const float SH[2][3] = { { 420, -.95f, 58 }, { 985, -1.05f, 66 } }; for (auto& h : SH) { float y = iceLine(1, true, h[0]) + 8; for (int k = 0; k < 9; k++) shard(s, h[0] + frange(q, -26, 26), y, h[1] + frange(q, -.85f, .85f), frange(q, .18f, .42f) * h[2], frange(q, 3, 7), 4.2f); shard(s, h[0], y + 4, h[1], h[2], h[2] * .11f, 3.6f); g_glint.push_back({ (int)(h[0] + cosf(h[1]) * h[2] * .7f), (int)(y + sinf(h[1]) * h[2] * .7f) }); for (int k = 0; k < 5; k++) shard(s, h[0] + frange(q, -20, 20), y + 5, h[1] + frange(q, -1.1f, 1.1f), frange(q, .14f, .26f) * h[2], frange(q, 3, 5), 5.2f); } }
    { Strip& s = g_ice[2]; for (int i = 0; i < 22; i++) { float x = i * 58.2f + frange(q, -18, 18); bundle(s, x, iceLine(2, false, fmodf(x + SKP, (float)SKP)) - 8, frange(q, 9, 22), frange(q, 22, 84), 2.5f, false, q); }
      for (int i = 0; i < 12; i++) { float x = i * 107 + frange(q, 0, 70); bundle(s, x, iceLine(2, true, fmodf(x, (float)SKP)) + 9, frange(q, 9, 20), frange(q, 12, 38), 2.3f, true, q); } }
    { Strip& s = g_ice[3]; for (float x = frange(q, 0, 30); x < SKP - 8; ) {   // in bunches and with gaps, long needles next to stumps
          const int kind = xrand(q) % 9; const float len = kind == 0 ? frange(q, 80, 128) : kind == 8 ? frange(q, 12, 26) : kind < 3 ? frange(q, 40, 74) : frange(q, 8, 34), w = kind == 0 || kind == 8 ? frange(q, 5, 9) : frange(q, 1.5f, 4.5f);
          icicle(s, x, iceLine(3, false, fmodf(x + SKP, (float)SKP)) - 6, len, w, .2f, false, xrand(q)); const float u = frange(q, 0, 1); x += kind < 4 && (xrand(q) & 1) ? frange(q, 4, 12) : 5 + u * u * 110; } }
}

// ---- what moves ----
// Something with far too many legs walks behind the back wall. Only its shadow comes through, and only where the ice is thin
static void iceShadow(int sx, int sy, float time) {
    float run = fmodf(time, 96.f), x = -190 + run * 13.5f, step = time * 1.7f, y = 168 + sinf(time * .5f) * 4 - sy; if (x > W + 200) return;
    static u8 done[H][W]; memset(done, 0, sizeof done); auto limb = [&](float ax, float ay, float bx, float by, float r0, float r1) { int x0 = tmax(0, (int)(tmin(ax, bx) - r0 - 1)), x1 = tmin(W - 1, (int)(tmax(ax, bx) + r0 + 1)), y0 = tmax(0, (int)(tmin(ay, by) - r0 - 1)), y1 = tmin(H - 1, (int)(tmax(ay, by) + r0 + 1)); float dx = bx - ax, dy = by - ay, l = tmax(.01f, dx * dx + dy * dy);
        for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) { if (done[j][i]) continue; float t = sat(((i - ax) * dx + (j - ay) * dy) / l), ex = ax + dx * t - i, ey = ay + dy * t - j, r = lerpf(r0, r1, t), d = sqrtf(ex * ex + ey * ey); if (d > r + 1.5f || (d > r - .5f && bayer8(i, j) > 30)) continue; done[j][i] = 1; int k = g_iceBack[j + sy][i + sx], X = i + sx, Y = j + sy; float thin = vnoise(X / 9.f, Y / 46.f, 430) + ((hash2(X / 3, Y / 38) & 255) / 255.f - .5f) * .35f; if (bayer8(i, j) / 64.f > (thin - .24f) * 3) continue; FB[j * W + i] = g_sky[tmax(0, k - 2)]; } };   // cloudy ice swallows parts of it
    for (int i = 0; i < 9; i++) { float u = i / 8.f, bx = x - i * 17.f, by = y + sinf(step * .6f - i * .7f) * 4 + (i == 0 ? -7 : 0); if (i) limb(bx + 17, y + sinf(step * .6f - (i - 1) * .7f) * 4 + (i == 1 ? -7 : 0), bx, by, 10 - u * 5, 9 - u * 5); if (i > 7 || !i) continue; for (int k = 0; k < 2; k++) { float a = step + i * 1.15f + k * PI, lift = tmax(0.f, sinf(a)) * 15, foot = bx + cosf(a) * 17 + (k ? 9 : -3), knee = bx + cosf(a) * 9 + (i < 4 ? 15 : -15); limb(bx, by, knee, by - 40 - k * 7 - lift * .4f, 2.6f, 1.9f); limb(knee, by - 40 - k * 7 - lift * .4f, foot + (i < 4 ? 20 : -20), y + 72 - lift, 1.9f, .6f); } }
    for (int k = 0; k < 2; k++) { float s = sinf(time * 1.1f + k) * 9; limb(x + 6, y - 9, x + 38, y - 38 + s + k * 14, 1.6f, 1.1f); limb(x + 38, y - 38 + s + k * 14, x + 78, y - 30 + s * 1.7f + k * 22, 1.1f, .5f); } limb(x + 8, y - 4, x + 20, y + 7, 3, .8f); limb(x + 7, y - 2, x + 15, y + 13, 3, .8f);   // feelers and jaws
}
static void iceGlints(double camx, int camy, float time) {   // light that runs over the crystals
    for (size_t i = 0; i < g_glint.size(); i++) { const Glint& g = g_glint[i]; if (i >= 3 && i < g_glint.size() - 0) continue; float t = fmodf(time * .5f + i * 1.37f, 3.1f); if (t > .5f) continue; int L = (int)(sinf(t / .5f * PI) * 7 + .5f), x = (int)floor(posMod(g.x - camx * ICE_H[1], SKP + 0.)), y = (int)floorf(g.y + ICE_Y[1] - camy * ICE_V[1]); if (x > W + 20) x -= SKP; for (int k = -L; k <= L; k++) { pset(x + k, y, g_sky[abs(k) < L / 2 + 1 ? 9 : 7]); pset(x, y + k, g_sky[abs(k) < L / 2 + 1 ? 9 : 7]); } }
}
static void iceDust(double camx, int camy, float time) {   // frost that sinks through the light
    for (int i = 0; i < 90; i++) { u32 h = hash2(i, 707); float par_ = .1f + (h & 7) * .05f, sp = 5 + (h >> 3 & 15) * .9f, fall = fmodf((h >> 8 & 511) + time * sp, 400.f); int x = (int)floor(posMod((h >> 9) % 900 + sinf(time * .35f + i * 1.7f) * 14 + time * 3 - camx * par_, 700.)) - 30, y = (int)floor(posMod(fall - camy * par_, 400.)) - 20; bool big = (h >> 20 & 7) == 0; int c = par_ > .3f ? 8 : par_ > .2f ? 7 : 5; if (((h >> 5) + (int)(time * 3)) % 11 == 0) c = 9; pset(x, y, g_sky[c]); if (big) { pset(x + 1, y, g_sky[c]); pset(x, y + 1, g_sky[c]); } }
}
