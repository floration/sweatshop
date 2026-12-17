// jungle.h - goochie: six concepts for what the jungle island's levels could look like, drawn in the game itself.
// Each look is a ground that scrolls toward you, scenery along both sides of the lane, and its own fog and sky.
// Game::look picks one (0: the normal sea); the self-test renders all six as test_results/0j*.png
#pragma once

static const char* JUNGLE_LOOK_NAME[7] = { "", "PALM BEACH LAGOON", "VINE RIVER GORGE", "ABOVE THE CANOPY", "TEMPLE RUINS", "LAVA FLOW", "FIREFLY SWAMP" };
static const char* JUNGLE_LOOK_SLUG[7] = { "", "lagoon", "river", "canopy", "temple", "lava", "swamp" };
static const char* JUNGLE_LOOK_SUB[7] = { "",
    "skim the sand past oasis pools, starfish and palms",
    "a green river under giant trees, vines and sun shafts",
    "over the treetops at sunset, giants in the mist",
    "stepped pyramids, stone heads and torches in the pouring rain",
    "down the volcano on a river of lava, smoke and embers",
    "night in the mangroves: glowing mushrooms and fireflies" };

// the fog and sky for a look
static void jungleLookSky(FrameDesc& F, int look) {
    F.uw = 0; F.dark = 0; F.vd = 0; F.cloudy = 0; F.cloudTint = 0; F.storm = 0;
    switch (look) {
    case 1: F.fogCol = V(1.0f, .66f, .48f); F.skyTop = V(.22f, .30f, .62f); F.fogD = 340; F.amb = .46f; break;
    case 2: F.fogCol = V(.42f, .62f, .40f); F.skyTop = V(.50f, .74f, .55f); F.fogD = 170; F.amb = .44f; F.cloudy = .35f; break;
    case 3: F.fogCol = V(1.0f, .72f, .42f); F.skyTop = V(.32f, .30f, .58f); F.fogD = 300; F.amb = .44f; break;   // goochie: the temple's old sunset, over the treetops
    case 4: F.fogCol = V(.46f, .50f, .53f); F.skyTop = V(.28f, .31f, .36f); F.fogD = 190; F.amb = .34f; F.cloudy = .9f; F.storm = 1; break;   // goochie: grey, cloudy and raining
    case 5: F.fogCol = V(.46f, .15f, .09f); F.skyTop = V(.12f, .04f, .07f); F.fogD = 210; F.amb = .30f; break;
    case 6: F.fogCol = V(.08f, .20f, .28f); F.skyTop = V(.02f, .03f, .10f); F.fogD = 160; F.amb = .24f; F.vd = .72f; F.cloudTint = 1; break;
    default: break;
    }
}

struct JLook { float scroll, time; vec3 cam; };

// a ground strip: rows fixed in the scrolling map (so features slide toward you without swimming), columns at xs.
// hf(x, m): height at map z m; cf(x, m, y): colour
template<class HF, class CF> static void jGround(std::vector<Vtx>& o, const JLook& L, const float* xs, int nx, HF hf, CF cf, int m = M_LIT) {
    const float S = 5; float mz0 = floorf((-430 - L.scroll) / S) * S, mz1 = L.cam.z + 6 - L.scroll;
    for (float mz = mz0; mz < mz1; mz += S) for (int i = 0; i + 1 < nx; i++) {
        float xa[4] = { xs[i], xs[i + 1], xs[i + 1], xs[i] }, ma[4] = { mz, mz, mz + S, mz + S };
        vec3 q[4], n[4], c[4];
        for (int k = 0; k < 4; k++) {
            float y = hf(xa[k], ma[k]); q[k] = V(xa[k], y, ma[k] + L.scroll); const float e = .6f;
            vec3 dx = V(2 * e, hf(xa[k] + e, ma[k]) - hf(xa[k] - e, ma[k]), 0), dz = V(0, hf(xa[k], ma[k] + e) - hf(xa[k], ma[k] - e), 2 * e);
            n[k] = norm(cross(dz, dx)); c[k] = cf(xa[k], ma[k], y);
        }
        const int ord[6] = { 0, 1, 2, 0, 2, 3 }; for (int k : ord) vtxN(o, q[k], n[k], c[k], m);
    }
}
// something every S along the run: fn(index, world z)
template<class FN> static void jEach(const JLook& L, float S, FN fn) {
    int k0 = (int)floorf((-420 - L.scroll) / S), k1 = (int)ceilf((L.cam.z + 10 - L.scroll) / S);
    for (int k = k0; k <= k1; k++) fn(k, k * S + L.scroll);
}
static float jr(int k, int j, int salt) { return hashf(k, j, (u32)salt * 2654435761u + 17); }
static void jLight(FrameDesc& F, vec3 p, float r, vec3 c) { if (F.lights.size() >= 16) return; Light l; l.pos = p; l.radius = r; l.col = c; F.lights.push_back(l); }

// ---- the pieces
static const Xf JI = xfAt(V(0, 0, 0));
static void jPalm(std::vector<Vtx>& o, vec3 b, float h, float lean, float rot, float t, u32 seed) {
    const int N = 7; vec3 ld = V(cosf(rot), 0, sinf(rot));
    auto P = [&](float u) { return b + ld * (lean * u * u * h) + V(0, u * h, 0); };
    for (int i = 0; i < N; i++) { float u0 = i / (float)N, u1 = (i + 1) / (float)N, w = .55f - .25f * u0;
        limb(o, JI, P(u0), P(u1) + V(0, .15f, 0), w, w, i & 1 ? V(.58f, .40f, .23f) : V(.46f, .31f, .18f)); }
    vec3 top = P(1); float s = h / 14;
    for (int c = 0; c < 3; c++) { float a = c * 2.1f + seed; sphere(o, top + V(cosf(a) * .5f, -.6f, sinf(a) * .5f) * s, .45f * s, V(.36f, .23f, .11f), M_LIT); }
    const int NF = 9;
    for (int f = 0; f < NF; f++) {
        float a = rot + f * 2 * PI / NF + (seed % 7) * .3f, sw = sinf(t * 1.3f + f + seed) * .12f, droop = 1.6f + ((seed >> f) & 3) * .4f;
        vec3 d = V(cosf(a), 0, sinf(a)), sd = V(-d.z, 0, d.x);
        vec3 rib[4] = { top, top + (d * 2.6f + V(0, 1.1f + sw, 0)) * s, top + (d * 5.0f + V(0, .5f + sw * 2, 0)) * s, top + (d * 6.6f - V(0, droop - sw * 3, 0)) * s };
        const float wd[4] = { .2f, 1.0f, .8f, 0 };
        vec3 lite = f & 1 ? V(.30f, .66f, .24f) : V(.38f, .76f, .30f), dark = f & 1 ? V(.16f, .42f, .16f) : V(.22f, .52f, .20f);
        for (int k = 0; k < 3; k++) for (int side = -1; side <= 1; side += 2) {
            vec3 A = rib[k], C = rib[k + 1], ea = A + sd * (side * wd[k] * s) - V(0, .35f * wd[k] * s, 0), ec = C + sd * (side * wd[k + 1] * s) - V(0, .35f * wd[k + 1] * s, 0);
            vec3 col = side < 0 ? lite : dark; tri(o, A, ea, ec, col, M_LIT); if (wd[k + 1] > 0) tri(o, A, ec, C, col, M_LIT); }
    }
}
// a giant rainforest tree: buttress roots, a tall trunk leaning a little, a wide lumpy crown
static void jTree(std::vector<Vtx>& o, vec3 b, float h, float r, vec3 lean, u32 seed, vec3 leaf) {
    vec3 bark = V(.38f, .29f, .21f), bark2 = V(.30f, .23f, .17f);
    auto P = [&](float u) { return b + V(0, u * h, 0) + lean * (u * u); };
    for (int i = 0; i < 5; i++) { float u0 = i / 5.0f, u1 = (i + 1) / 5.0f, w = r * (1 - .45f * u0); limb(o, JI, P(u0), P(u1) + V(0, .2f, 0), w, w, i & 1 ? bark : bark2); }
    for (int k = 0; k < 5; k++) { float a = k * 1.26f + seed; vec3 d = V(cosf(a), 0, sinf(a)); limb(o, JI, b + d * (r * 2.8f) - V(0, .6f, 0), b + V(0, h * .2f, 0) + d * (r * .5f), r * .22f, r * .6f, bark2); }
    vec3 top = P(1);
    for (int k = 0; k < 4; k++) { float a = k * 1.57f + seed * .7f; vec3 d = V(cosf(a), 0, sinf(a)); limb(o, JI, P(.8f), top + d * (r * 3.5f) + V(0, r * .5f, 0), r * .25f, r * .25f, bark); }
    for (int k = 0; k < 6; k++) { float a = k * 1.05f + seed * .7f; vec3 c = top + V(cosf(a) * r * 3.4f, (k & 1) * r * .9f, sinf(a) * r * 2.6f);
        ellip(o, xfAt(c), V(0, 0, 0), V(r * 3.4f, r * 1.7f, r * 3.0f), 9, 5, leaf * (.85f + .12f * (k % 3)), leaf * .55f); }
    ellip(o, xfAt(top + V(0, r * 1.3f, 0)), V(0, 0, 0), V(r * 4.2f, r * 2.1f, r * 3.6f), 10, 6, leaf * 1.08f, leaf * .6f);
}
static void jVine(std::vector<Vtx>& o, vec3 a, float Ln, float t, u32 seed, vec3 col = V(.22f, .42f, .16f)) {
    vec3 p = a; const int N = 8;
    for (int i = 1; i <= N; i++) { float u = i / (float)N; vec3 q = a + V(sinf(t * .9f + seed + u * 2) * u * u * 1.5f, -u * Ln, cosf(t * .7f + seed) * u * u * .6f);
        limb(o, JI, p, q, .09f, .09f, col); if (i % 2 == 0) ellip(o, xfAt(q), V(0, 0, 0), V(.5f, .13f, .32f), 5, 3, col * 1.4f, col); p = q; }
}
static void jBush(std::vector<Vtx>& o, vec3 b, float s, vec3 col, u32 seed) {
    for (int k = 0; k < 4; k++) { float a = k * 1.7f + seed; ellip(o, xfAt(b + V(cosf(a) * s * .7f, s * (.3f + (k == 0) * .4f), sinf(a) * s * .5f)), V(0, 0, 0), V(s, s * .7f, s * .8f), 7, 4, col * (.9f + .1f * (k & 1)), col * .6f); }
}

// ---- the looks
static void drawJungleLook(FrameDesc& F, int look, float scroll, float time, vec3 cam) {
    std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow; JLook L = { scroll, time, cam };
    const float SY = SEA_Y;
    switch (look) {
    case 1: {   // PALM BEACH LAGOON (goochie: sand, not sea): a rippled sand floor down the middle, oasis-style clear turquoise
                // pools in it, starfish, shells, sand dollars and coconuts lying about; palms, stilt huts and jungle hills each side
        auto pool = [&](float x, float m) { return smooth(.58f, .72f, cnNoise(x * .055f + 11, m * .028f)) * (1 - smooth(22, 30, fabsf(x))); };   // 0 sand .. 1 a pool
        auto hf = [&](float x, float m) { float ax = fabsf(x); return SY - .3f + .18f * sinf(m * .9f + sinf(x * .15f) * 1.5f) - pool(x, m) * .9f
            + smooth(26, 36, ax) * 1.6f + smooth(36, 75, ax) * (4 + 7 * cnNoise(m * .02f, ax * .03f + (x < 0 ? 7 : 0))); };
        auto cf = [&](float x, float m, float y) { (void)y; float ax = fabsf(x), rip = .5f + .5f * sinf(m * .9f + sinf(x * .15f) * 1.5f), pk = pool(x, m);
            vec3 sand = mix(V(.86f, .76f, .55f), V(.97f, .88f, .66f), rip * .7f + cnNoise(x * .2f, m * .2f) * .3f);
            vec3 c = mix(sand, mix(V(.45f, .86f, .80f), V(.12f, .62f, .70f), smooth(.4f, 1, pk)), smooth(.05f, .35f, pk));   // pale shallows into clear turquoise
            return ax < 36 ? c : mix(V(.34f, .62f, .26f), V(.22f, .48f, .2f), smooth(45, 90, ax)); };
        const float XS[] = { -170, -110, -80, -60, -46, -38, -32, -28, -24, -21, -18, -15, -12, -9, -6, -3, 0, 3, 6, 9, 12, 15, 18, 21, 24, 28, 32, 38, 46, 60, 80, 110, 170 };
        jGround(o, L, XS, 33, hf, cf);
        jEach(L, 3, [&](int k, float z) { for (int j = 0; j < 3; j++) {   // beach things lying on the sand
            float x = (jr(k, j, 20) - .5f) * 50, m = z - scroll, kind = jr(k, j, 21); if (jr(k, j, 22) < .45f) continue;
            float pk = pool(x, m); vec3 p = V(x, hf(x, m) + .02f, z + (jr(k, j, 23) - .5f) * 2.5f); float rot = jr(k, j, 24) * 6.28f;
            if (pk > .3f) { if (kind < .3f) sprite(g, p + V(0, .15f, 0), .6f, G_SOFT, V(.9f, 1, 1), .35f + .25f * sinf(time * 4 + k + j)); continue; }   // glints on the pools
            if (kind < .34f) {   // a starfish: five tapering arms, a puffy middle
                vec3 sc = kind < .12f ? V(1, .45f, .25f) : kind < .24f ? V(.95f, .30f, .40f) : V(1, .70f, .25f); float r = 1.3f + jr(k, j, 25) * .8f;
                ellip(o, xfAt(p + V(0, .1f, 0)), V(0, 0, 0), V(r * .32f, .12f, r * .32f), 7, 3, sc, sc * .7f);
                for (int a = 0; a < 5; a++) { float aa = rot + a * 2 * PI / 5; limb(o, JI, p + V(0, .1f, 0), p + V(cosf(aa) * r, .04f, sinf(aa) * r), .17f * r, .05f, sc); }
            } else if (kind < .52f) {   // a scallop shell: a fan of ribs
                vec3 shc = jr(k, j, 26) < .5f ? V(1, .86f, .78f) : V(.98f, .72f, .62f);
                for (int r2 = -3; r2 <= 3; r2++) { float aa = rot + r2 * .22f; limb(o, JI, p, p + V(cosf(aa) * 1.4f, .2f - fabsf((float)r2) * .04f, sinf(aa) * 1.4f), .1f, .18f, shc * (r2 & 1 ? 1.0f : .88f)); }
            } else if (kind < .64f) {   // a sand dollar
                ellip(o, xfAt(p + V(0, .04f, 0)), V(0, 0, 0), V(.6f, .05f, .6f), 10, 2, V(.93f, .9f, .82f), V(.8f, .76f, .66f));
                for (int a = 0; a < 5; a++) { float aa = rot + a * 2 * PI / 5; box(o, JI, p + V(cosf(aa) * .28f, .09f, sinf(aa) * .28f), V(.05f, .01f, .05f), V(.7f, .64f, .52f)); }
            } else if (kind < .76f) {   // a fallen coconut, maybe split open
                sphere(o, p + V(0, .45f, 0), .5f, V(.38f, .25f, .13f), M_LIT); if (jr(k, j, 27) < .4f) sphere(o, p + V(.55f, .3f, .2f), .38f, V(.97f, .95f, .9f), M_LIT);
            } else if (kind < .88f) {   // pebbles
                for (int q = 0; q < 3; q++) ellip(o, xfAt(p + V(cosf(rot + q * 2) * .6f, .12f, sinf(rot + q * 2) * .6f)), V(0, 0, 0), V(.32f, .16f, .26f), 6, 3, V(.62f, .6f, .56f), V(.45f, .43f, .4f));
            } else {   // a spiral sea shell
                for (int q = 0; q < 4; q++) ellip(o, xfAt(p + V(cosf(rot) * q * .2f, .18f + q * .07f, sinf(rot) * q * .2f)), V(0, 0, 0), V(.34f - q * .07f, .2f - q * .03f, .34f - q * .07f), 7, 3, V(1, .8f, .62f) * (q & 1 ? .9f : 1.0f), V(.85f, .6f, .45f));
            } } });
        jEach(L, 12, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { if (jr(k, sd, 1) < .25f) continue; float x = sd * (27 + jr(k, sd, 2) * 9); x += 0;
            jPalm(o, V(x, hf(x, z - scroll) - .3f, z + jr(k, sd, 3) * 5), 14 + jr(k, sd, 4) * 6, .3f + jr(k, sd, 5) * .2f, (sd > 0 ? PI : 0) + (jr(k, sd, 6) - .5f) * .8f, time, (u32)(k * 7 + sd + 50)); } });
        jEach(L, 20, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { float x = sd * (55 + jr(k, sd, 7) * 40); jTree(o, V(x, hf(x, z - scroll) - .5f, z), 22 + jr(k, sd, 8) * 10, 1.2f, V(0, 0, 0), (u32)(k * 3 + sd + 9), V(.20f, .46f, .20f)); } });
        jEach(L, 110, [&](int k, float z) { float sd = (k & 1) ? 1.0f : -1.0f, x = sd * 23;   // a hut on stilts out over the shallows
            for (int i = 0; i < 4; i++) limb(o, JI, V(x + (i & 1 ? 2.2f : -2.2f), SY - 1.5f, z + (i & 2 ? 2.2f : -2.2f)), V(x + (i & 1 ? 2.2f : -2.2f), SY + 3.2f, z + (i & 2 ? 2.2f : -2.2f)), .18f, .18f, V(.42f, .3f, .2f));
            box(o, JI, V(x, SY + 3.3f, z), V(3.2f, .2f, 3.2f), V(.55f, .4f, .26f)); box(o, JI, V(x, SY + 5, z), V(2.3f, 1.6f, 2.3f), V(.72f, .56f, .34f));
            spike(o, JI, V(x, SY + 6.5f, z), V(x, SY + 10.5f, z), 4.2f, 9, V(.86f, .72f, .38f)); box(o, JI, V(x - sd * 2.32f, SY + 4.6f, z), V(.05f, .9f, .7f), V(.15f, .1f, .08f)); });
        jEach(L, 70, [&](int k, float z) { float sd = (k & 1) ? -1.0f : 1.0f; drawStack(o, V(sd * (16 + jr(k, 0, 9) * 3), SY, z + 20), 3 + jr(k, 1, 9) * 3, (u32)k * 13 + 5); });
        break; }
    case 2: {   // VINE RIVER GORGE: a green river, steep mossy banks, giant trees meeting overhead, vines hanging, sun shafts
        auto wf = [&](float x, float m) { return SY + .08f * sinf(x * .3f + m * .2f + time); };
        auto wc = [&](float x, float m, float y) { (void)y; float n = cnNoise(x * .08f, (m - time * 8) * .04f); return mix(V(.10f, .32f, .26f), V(.22f, .52f, .40f), n); };
        float XW[10]; for (int i = 0; i < 10; i++) XW[i] = -18 + i * 4; jGround(o, L, XW, 10, wf, wc);
        auto hf = [&](float x, float m) { float ax = fabsf(x); return SY - .5f + smooth(15, 27, ax) * 13 + smooth(27, 70, ax) * 10 + cnNoise(m * .03f, ax * .05f + (x < 0 ? 3 : 0)) * 5 * smooth(18, 30, ax); };
        auto cf = [&](float x, float m, float y) { (void)m; float ax = fabsf(x); return mix(V(.33f, .27f, .19f), mix(V(.22f, .44f, .17f), V(.16f, .34f, .14f), smooth(30, 70, ax)), smooth(SY + .5f, SY + 4, y)); };
        const float XL[] = { -170, -100, -66, -44, -33, -27, -23, -20, -17.5f, -16 }, XR[] = { 16, 17.5f, 20, 23, 27, 33, 44, 66, 100, 170 };
        jGround(o, L, XL, 10, hf, cf); jGround(o, L, XR, 10, hf, cf);
        jEach(L, 15, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { float x = sd * (25 + jr(k, sd, 1) * 14);
            jTree(o, V(x, hf(x, z - scroll) - .5f, z + jr(k, sd, 2) * 6), 32 + jr(k, sd, 3) * 10, 1.5f + jr(k, sd, 4) * .5f, V(-sd * (4 + jr(k, sd, 5) * 6), 0, 0), (u32)(k * 5 + sd + 3), V(.17f, .40f, .15f));
            jBush(o, V(sd * (17 + jr(k, sd, 6) * 4), hf(sd * 18.0f, z - scroll), z + 4), 1.4f, V(.24f, .5f, .2f), (u32)k); } });
        jEach(L, 6, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { if (jr(k, sd, 7) < .35f) continue; jVine(o, V(sd * (9 + jr(k, sd, 8) * 12), SY + 36, z), 20 + jr(k, sd, 9) * 14, time, (u32)(k * 3 + sd)); } });
        jEach(L, 22, [&](int k, float z) { float x = (jr(k, 0, 10) - .5f) * 40; if (z > -10) return; beam(g, V(x, SY + 34, z), V(x + 7, SY, z + 4), 3.5f, V(.95f, 1, .7f), .32f, cam, G_SHAFT); });
        for (int i = 0; i < 40; i++) { float z = -10 - jr(i, 0, 11) * 140, x = (jr(i, 1, 11) - .5f) * 34; if (jr(i, 2, 11) < .5f) continue; sprite(g, V(x, SY + .1f, z), .5f, G_SOFT, V(.9f, 1, .8f), .25f + .2f * sinf(time * 5 + i)); }   // glints on the water
        break; }
    case 3: {   // ABOVE THE CANOPY: a rolling carpet of treetops, flowering ones here and there, emergent giants, mist, far mountains
        const vec3 GR[4] = { { .20f, .46f, .18f }, { .26f, .54f, .20f }, { .16f, .38f, .17f }, { .30f, .50f, .16f } }, FLW[3] = { { .95f, .45f, .65f }, { 1, .62f, .25f }, { .95f, .85f, .3f } };
        jEach(L, 9, [&](int k, float z) { for (int j = -12; j <= 12; j++) { float x = j * 9 + (jr(k, j, 1) - .5f) * 5, zz = z + (jr(k, j, 2) - .5f) * 5, r = 5.5f + jr(k, j, 3) * 3;
            float hv = jr(k, j, 4); vec3 c = hv < .08f ? FLW[(int)(jr(k, j, 5) * 3) % 3] : GR[(int)(hv * 4) % 4];
            ellip(o, xfAt(V(x, SY - 5.5f + jr(k, j, 6) * 2.5f, zz)), V(0, 0, 0), V(r, r * .65f, r * .9f), 8, 4, c, c * .55f); } });
        jEach(L, 38, [&](int k, float z) { float sd = (k & 1) ? 1.0f : -1.0f, x = sd * (16 + jr(k, 0, 7) * 45); vec3 b = V(x, SY - 8, z);   // an emergent giant: bare trunk, an umbrella crown high above
            limb(o, JI, b, b + V(0, 22, 0), 1.1f, 1.1f, V(.6f, .56f, .5f)); for (int i = 0; i < 4; i++) { float a = i * 1.57f + k; limb(o, JI, b + V(0, 19, 0), b + V(cosf(a) * 6, 24, sinf(a) * 5), .35f, .35f, V(.55f, .5f, .45f)); }
            ellip(o, xfAt(b + V(0, 25, 0)), V(0, 0, 0), V(10, 2.6f, 8), 10, 5, V(.24f, .5f, .22f), V(.14f, .32f, .14f)); });
        jEach(L, 16, [&](int k, float z) { for (int j = 0; j < 3; j++) { float x = (jr(k, j, 8) - .5f) * 140; sprite(g, V(x, SY - 1 + jr(k, j, 9) * 2, z), 9 + jr(k, j, 10) * 8, G_SOFT, V(1, .78f, .6f), .14f); } });   // mist lying on the leaves, warm in the sunset
        for (int i = 0; i < 5; i++) { float x = -160 + i * 80 + (i & 1) * 20; spike(o, JI, V(x, SY - 12, -400), V(x + 8, SY + 50 + (i % 3) * 18, -405), 55, 10, V(.30f, .42f, .42f), M_LIT, false); }   // blue mountains far away
        break; }
    case 4: {   // TEMPLE RUINS: a stone causeway through the grass, stepped pyramids, columns, stone heads, torches
        auto hf = [&](float x, float m) { float ax = fabsf(x); return SY + smooth(13, 30, ax) * (1 + 2.5f * cnNoise(m * .04f, ax * .06f)); };
        auto cf = [&](float x, float m, float y) { (void)y; float ax = fabsf(x); if (ax < 12) { int c = ((int)floorf(x / 4) + (int)floorf(m / 4)) & 1; vec3 st = c ? V(.58f, .56f, .50f) : V(.50f, .49f, .45f); return mix(st, V(.36f, .48f, .26f), cnNoise(x * .3f, m * .3f) * .55f); }
            return mix(V(.32f, .54f, .22f), V(.24f, .44f, .18f), cnNoise(x * .05f, m * .05f)); };
        float XS[19]; for (int i = 0; i < 19; i++) { float s = i / 9.0f - 1; XS[i] = (s < 0 ? -1 : 1) * s * s * 170; } XS[8] = -12; XS[10] = 12; XS[7] = -24; XS[11] = 24;
        jGround(o, L, XS, 19, hf, cf);
        jEach(L, 95, [&](int k, float z) { float sd = (k & 1) ? 1.0f : -1.0f, x = sd * (46 + jr(k, 0, 1) * 14); vec3 b = V(x, SY - .5f, z);   // a stepped pyramid
            for (int t = 0; t < 6; t++) { float w = 13 - t * 1.9f; box(o, JI, b + V(0, t * 3.2f + 1.6f, 0), V(w, 1.6f, w), t & 1 ? V(.56f, .57f, .48f) : V(.48f, .53f, .40f)); }
            for (int t = 0; t < 12; t++) box(o, JI, b + V(-sd * (13 - t * .95f), t * 1.6f + .8f, 0), V(1.2f, .8f, 2.6f), V(.62f, .6f, .52f));   // the stair down its face
            vec3 tp = b + V(0, 19.2f, 0); box(o, JI, tp + V(0, 2.4f, 0), V(3.4f, 2.4f, 3.4f), V(.6f, .58f, .5f)); box(o, JI, tp + V(-sd * 3.42f, 1.6f, 0), V(.05f, 1.5f, 1.1f), V(.08f, .06f, .05f));
            for (int s2 = -1; s2 <= 1; s2 += 2) { vec3 fp = tp + V(-sd * 3.6f, 3.4f, s2 * 2.4f); sprite(g, fp, 1.4f + .3f * sinf(time * 9 + s2), G_SOFT, V(1, .55f, .15f), .8f); sprite(g, fp + V(0, .6f, 0), .8f, G_SOFT, V(1, .9f, .5f), .8f); }
            for (int v = 0; v < 5; v++) jVine(o, b + V(-sd * (10 - v * 1.6f), 16 - v * 2.5f, (v - 2) * 4.0f), 6 + v, time, (u32)(k + v), V(.2f, .4f, .15f)); });
        jEach(L, 13, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { float x = sd * (15 + jr(k, sd, 2) * 3), hh = 4 + jr(k, sd, 3) * 11; vec3 b = V(x, SY, z); vec3 st = V(.66f, .64f, .56f);
            if (jr(k, sd, 4) < .2f) { limb(o, JI, b + V(0, 1, 0), b + V(sd * 7, 1, -3), 1.0f, 1.0f, st); continue; }   // a fallen one
            limb(o, JI, b, b + V(0, hh, 0), 1.0f, 1.0f, st); box(o, JI, b + V(0, .4f, 0), V(1.5f, .4f, 1.5f), st * .9f);
            if (hh > 9) box(o, JI, b + V(0, hh + .4f, 0), V(1.6f, .45f, 1.6f), st * .95f); else for (int c = 0; c < 3; c++) box(o, JI, b + V(sd * (2 + c * 1.3f), .5f, c - 1.0f), V(.5f, .5f, .5f), st * .85f); } });
        jEach(L, 60, [&](int k, float z) { float sd = (k & 1) ? -1.0f : 1.0f, x = sd * 23; vec3 b = V(x, SY, z + 30), st = V(.5f, .5f, .44f);   // a great stone head, eyes glowing
            box(o, JI, b + V(0, 4.5f, 0), V(3.2f, 4.5f, 3), st); box(o, JI, b + V(-sd * 3.1f, 4.2f, 0), V(.5f, 1.6f, .7f), st * .9f); box(o, JI, b + V(-sd * 3.1f, 2.0f, 0), V(.3f, .35f, 1.6f), V(.15f, .12f, .1f));
            for (int e = -1; e <= 1; e += 2) { box(o, JI, b + V(-sd * 3.15f, 6.2f, e * 1.3f), V(.2f, .5f, .7f), V(.1f, .08f, .07f)); sprite(g, b + V(-sd * 3.4f, 6.2f, e * 1.3f), .8f, G_SOFT, V(.4f, 1, .6f), .9f); }
            box(o, JI, b + V(0, 9.4f, 0), V(3.4f, .5f, 3.2f), V(.36f, .5f, .26f)); });
        jEach(L, 26, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { vec3 b = V(sd * 11.5f, SY, z + sd * 6);   // torches along the causeway
            limb(o, JI, b, b + V(0, 4, 0), .15f, .15f, V(.35f, .25f, .15f)); box(o, JI, b + V(0, 4.2f, 0), V(.45f, .25f, .45f), V(.3f, .28f, .26f));
            float fl = .85f + .15f * sinf(time * 13 + k + sd); sprite(g, b + V(0, 5, 0), 1.3f * fl, G_SOFT, V(1, .5f, .12f), .85f); sprite(g, b + V(0, 4.8f, 0), .6f, G_SOFT, V(1, .95f, .6f), .9f);
            if (z > -90 && z < 10) jLight(F, b + V(0, 5, 0), 16, V(1, .55f, .2f) * 1.4f); } });
        jEach(L, 18, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { float x = sd * (75 + jr(k, sd, 9) * 40); jTree(o, V(x, hf(x, z - scroll), z), 24 + jr(k, sd, 10) * 10, 1.3f, V(0, 0, 0), (u32)(k + sd), V(.20f, .42f, .18f)); } });
        // goochie: rain. Slanted streaks falling all round you (they live in camera space, so they never run out), splashes
        // ringing out on the causeway, and now and then a flicker of lightning far off in the clouds
        for (int i = 0; i < 520; i++) { float fx = jr(i, 0, 40), fz = jr(i, 1, 40), sp = 34 + jr(i, 2, 40) * 16;
            float y = SY + 30 - fmodf(time * sp + jr(i, 3, 40) * 30, 30.0f);
            // goochie: the drops rush at you faster than the level does, and each streak points straight along the run, so
            // they all fan out from the vanishing point in the middle of the screen
            float dz = fmodf(fz * 110 + 1000 - (scroll * 1.6f + time * 25), 110.0f);
            vec3 p = V(cam.x + (fx - .5f) * 70, y, cam.z - 9 - dz);
            float near_ = smooth(9, 22, cam.z - p.z);   // the closest drops fade so they don't slash across the screen
            beam(g, p, p + V(0, -2.4f, 3.6f), .06f, V(.78f, .85f, .95f), .65f * (.25f + .75f * near_), cam); }
        for (int i = 0; i < 40; i++) { float f = fmodf(time * 2.2f + jr(i, 0, 41), 1.0f);   // splashes: pinned to the ground, so they scroll past with the level
            float z = -64 + fmodf(jr(i, 2, 41) * 60 + scroll + 6000, 60.0f); vec3 p = V((jr(i, 1, 41) - .5f) * 22, SY + .06f, z);
            sprite(g, p, .3f + f * 1.1f, G_RING, V(.8f, .88f, 1), .5f * (1 - f)); }
        { float ph = fmodf(time, 7.3f); if (ph < .35f) { float a = (ph < .08f || (ph > .16f && ph < .24f)) ? 1.0f : .3f;
            sprite(g, V(-40, SY + 70, -360), 140, G_SOFT, V(.75f, .8f, 1), .35f * a); } }
        break; }
    case 5: {   // LAVA FLOW: a river of lava down black rock, smoking vents, charred trees, the volcano erupting ahead
        auto lf = [&](float x, float m) { (void)x; (void)m; return SY - .25f; };
        auto lc = [&](float x, float m, float y) { (void)y; float n = cnNoise(x * .18f, (m - time * 7) * .05f), n2 = cnNoise(x * .5f + 3, (m - time * 9) * .15f); float k = smooth(.35f, .75f, n * .7f + n2 * .3f); return mix(V(.30f, .05f, .02f), mix(V(1, .42f, .08f), V(1, .85f, .35f), n2), k); };
        float XW[8]; for (int i = 0; i < 8; i++) XW[i] = -12 + i * (24.0f / 7); jGround(o, L, XW, 8, lf, lc, M_EMIT);
        auto hf = [&](float x, float m) { float ax = fabsf(x); return SY - .6f + smooth(10, 16, ax) * 3.5f + smooth(16, 70, ax) * 14 + (cnNoise(m * .05f, ax * .1f) * 3 + fabsf(sinf(m * .09f + ax * .2f)) * 2) * smooth(14, 22, ax); };
        auto cf = [&](float x, float m, float y) { (void)m; (void)y; float ax = fabsf(x); return mix(V(.75f, .28f, .08f), mix(V(.17f, .14f, .15f), V(.26f, .22f, .22f), cnNoise(x * .1f, m * .1f)), smooth(10.5f, 14, ax)); };
        const float XL[] = { -170, -100, -66, -44, -30, -22, -17, -14, -12, -10.5f }, XR[] = { 10.5f, 12, 14, 17, 22, 30, 44, 66, 100, 170 };
        jGround(o, L, XL, 10, hf, cf); jGround(o, L, XR, 10, hf, cf);
        jEach(L, 16, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { if (jr(k, sd, 1) < .3f) continue; float x = sd * (19 + jr(k, sd, 2) * 40); vec3 b = V(x, hf(x, z - scroll) - .3f, z);   // charred trees
            float h = 7 + jr(k, sd, 3) * 7; limb(o, JI, b, b + V(sd * .8f, h, 0), .4f, .4f, V(.08f, .07f, .07f));
            for (int i = 0; i < 3; i++) { float a = i * 2.1f + k; vec3 p0 = b + V(sd * .8f * (.5f + i * .15f), h * (.5f + i * .15f), 0); limb(o, JI, p0, p0 + V(cosf(a) * 2.5f, 2.2f, sinf(a) * 1.5f), .15f, .15f, V(.1f, .08f, .08f)); } } });
        jEach(L, 30, [&](int k, float z) { float sd = (k & 1) ? 1.0f : -1.0f, x = sd * (16 + jr(k, 0, 4) * 22); vec3 b = V(x, hf(x, z - scroll), z);   // a smoking vent
            sprite(g, b + V(0, .5f, 0), 3, G_SOFT, V(1, .4f, .1f), .6f);
            for (int i = 0; i < 7; i++) { float f = fmodf(time * .25f + i / 7.0f + k * .13f, 1.0f); sphere(o, b + V(sinf(i + time) * f * 2, f * 22, -f * 4), (.8f + f * 3.5f) * smooth(0, .15f, f), mix(V(.12f, .1f, .1f), V(.3f, .27f, .27f), f), M_LIT); } });
        { vec3 vb = V(30, SY - 6, -380);   // the volcano ahead, erupting
          spike(o, JI, vb, vb + V(0, 95, 0), 95, 12, V(.16f, .11f, .11f), M_LIT, false);
          sprite(g, vb + V(0, 95, 0), 22, G_SOFT, V(1, .4f, .1f), .9f); sprite(g, vb + V(0, 98, 0), 10, G_SOFT, V(1, .85f, .4f), .8f);
          for (int i = 0; i < 4; i++) { float a = -.8f + i * .5f; beam(g, vb + V(0, 94, 0), vb + V(sinf(a) * 60, 94 - 70, -cosf(a) * 10), 4, V(1, .45f, .1f), .55f, cam); }
          for (int i = 0; i < 12; i++) { float f = fmodf(time * .08f + i / 12.0f, 1.0f); sphere(o, vb + V(f * 50, 100 + f * 90, 0), 8 + f * 30, mix(V(.12f, .08f, .08f), V(.25f, .2f, .2f), f), M_LIT); } }
        for (int i = 0; i < 160; i++) { float x = (jr(i, 0, 5) - .5f) * 90, z = -5 - jr(i, 1, 5) * 200, f = fmodf(time * (.3f + jr(i, 2, 5) * .4f) + jr(i, 3, 5), 1.0f);   // embers rising
            sprite(g, V(x + sinf(time * 2 + i) * 1.5f, SY + f * 28, z), .22f + .2f * jr(i, 4, 5), G_SOFT, mix(V(1, .9f, .4f), V(1, .3f, .05f), f), 1 - f); }
        for (int i = 0; i < 5; i++) jLight(F, V(0, SY + 2, -i * 30.0f), 34, V(1, .4f, .1f) * 1.6f);
        break; }
    case 6: {   // FIREFLY SWAMP: black water, lily pads and lotus, mangroves on arched roots, glowing mushrooms, fireflies, the moon
        auto wf = [&](float x, float m) { return SY + .05f * sinf(x * .4f + m * .3f + time * .8f); };
        auto wc = [&](float x, float m, float y) { (void)y; float n = cnNoise(x * .06f, m * .06f), n2 = .5f + .5f * sinf(x * .11f + m * .045f + n * 5);   // goochie: purple and blue water, in swirling bands
            return mix(mix(V(.16f, .06f, .30f), V(.30f, .12f, .48f), n), mix(V(.06f, .14f, .48f), V(.12f, .30f, .72f), n), smooth(.3f, .7f, n2)); };
        float XS[17]; for (int i = 0; i < 17; i++) { float s = i / 8.0f - 1; XS[i] = (s < 0 ? -1 : 1) * s * s * 170; } jGround(o, L, XS, 17, wf, wc);
        jEach(L, 4, [&](int k, float z) { for (int j = 0; j < 4; j++) { float x = (jr(k, j, 1) - .5f) * 70; if (fabsf(x) < 4 && jr(k, j, 2) < .7f) continue; if (jr(k, j, 3) < .45f) continue;
            ellip(o, xfAt(V(x, SY + .05f, z)), V(0, 0, 0), V(1.3f, .06f, 1.1f), 9, 2, V(.16f, .42f, .16f), V(.1f, .3f, .1f));
            if (jr(k, j, 4) < .2f) { vec3 lp = V(x + .3f, SY + .4f, z); ellip(o, xfAt(lp), V(0, 0, 0), V(.45f, .35f, .45f), 7, 4, V(1, .6f, .85f), V(.9f, .45f, .7f)); sprite(g, lp, 1.2f, G_SOFT, V(1, .5f, .8f), .35f); } } });
        jEach(L, 15, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { float x = sd * (19 + jr(k, sd, 5) * 26); vec3 b = V(x, SY, z + jr(k, sd, 6) * 6); vec3 bark = V(.22f, .18f, .15f);   // a mangrove
            limb(o, JI, b + V(0, 3, 0), b + V(sd * -1.0f, 15, 0), .6f, .6f, bark);
            for (int r = 0; r < 7; r++) { float a = r * .9f + k; vec3 d = V(cosf(a), 0, sinf(a)), mid = b + d * 2.6f + V(0, 4.2f, 0); limb(o, JI, b + d * 4.8f - V(0, .5f, 0), mid, .14f, .14f, bark); limb(o, JI, mid, b + V(0, 3.2f, 0), .16f, .16f, bark); }
            for (int c = 0; c < 4; c++) { float a = c * 1.6f + k; ellip(o, xfAt(b + V(sd * -1.0f + cosf(a) * 3.5f, 15.5f + (c & 1), sinf(a) * 3)), V(0, 0, 0), V(4.5f, 2.2f, 4), 8, 4, c & 1 ? V(.14f, .62f, .58f) : V(.20f, .74f, .66f), V(.06f, .32f, .32f)); }   // goochie: teal treetops
            for (int v = 0; v < 3; v++) jVine(o, b + V(sd * -1.0f + (v - 1) * 2.5f, 14, (v - 1) * 1.5f), 6 + v * 2, time, (u32)(k + v), V(.30f, .36f, .28f)); } });
        jEach(L, 9, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { if (jr(k, sd, 7) < .3f) continue; float x = sd * (12 + jr(k, sd, 8) * 16), h = 1.5f + jr(k, sd, 9) * 5, r = 1.2f + jr(k, sd, 10) * 2;   // glowing mushrooms
            vec3 b = V(x, SY, z), cc = jr(k, sd, 11) < .5f ? V(.3f, 1, .9f) : V(1, .4f, .95f);
            limb(o, JI, b, b + V(0, h, 0), r * .22f, r * .22f, V(.75f, .75f, .7f)); ellip(o, xfAt(b + V(0, h, 0)), V(0, 0, 0), V(r, r * .6f, r), 10, 6, cc * .78f, cc * .4f, M_EMIT, true);   // goochie: toned down, they glowed too hard
            sprite(g, b + V(0, h + r * .2f, 0), r * 1.9f, G_SOFT, cc, .16f); if (z > -80 && z < 10) jLight(F, b + V(0, h, 0), 11, cc * .55f); } });
        for (int i = 0; i < 380; i++) { float x = (jr(i, 0, 12) - .5f) * 80, z = -3 - jr(i, 1, 12) * 180, y = SY + 1 + jr(i, 2, 12) * 14;   // fireflies
            float bl = .5f + .5f * sinf(time * (1.5f + jr(i, 3, 12) * 2) + i * 1.7f); if (bl < .3f) continue;
            sprite(g, V(x + sinf(time * .7f + i) * 1.2f, y + sinf(time * 1.1f + i * .3f) * .8f, z), .18f + .1f * bl, G_SOFT, V(.85f, 1, .35f), bl); sprite(g, V(x + sinf(time * .7f + i) * 1.2f, y + sinf(time * 1.1f + i * .3f) * .8f, z), .7f, G_SOFT, V(.6f, 1, .3f), .12f * bl); }
        sprite(g, V(-70, 75, -420), 14, G_SOFT, V(.95f, .97f, 1), 1); sprite(g, V(-70, 75, -420), 40, G_SOFT, V(.5f, .7f, 1), .25f);   // the moon
        break; }
    default: break;
    }
}
