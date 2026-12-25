// jungle.h - goochie: seven looks for the jungle island's levels, drawn in the game itself.
// Each look is a ground that scrolls toward you, scenery along both sides of the lane, and its own fog and sky.
// Game::look picks one (0: the normal sea); the self-test renders them all as test_results/0j*.png
#pragma once

static const char* JUNGLE_LOOK_NAME[8] = { "", "PALM BEACH LAGOON", "VINE RIVER GORGE", "ABOVE THE CANOPY", "TEMPLE RUINS", "LAVA FLOW", "CRYSTAL GROTTO", "MOONLIT CANOPY" };
static const char* JUNGLE_LOOK_SLUG[8] = { "", "lagoon", "river", "canopy", "temple", "lava", "grotto", "night" };
static const char* JUNGLE_LOOK_SUB[8] = { "",
    "skim the sand past oasis pools, starfish and palms",
    "a green river under giant trees, vines and sun shafts",
    "over the treetops at sunset, giants in the mist",
    "stepped pyramids, stone heads and torches in the pouring rain",
    "down the volcano on a river of lava, smoke and embers",
    "an underground river lit by giant crystals",
    "over the treetops by the light of a big moon" };

// goochie: no two levels share a sky (the numbers match sunsetSky in shaders\common.glsl)
enum { SKY_SUNSET = 0, SKY_ASH = 1, SKY_DAY = 2, SKY_MANGO = 3, SKY_MACKEREL = 4, SKY_NIGHT = 5 };
// the fog and sky for a look
static void jungleLookSky(FrameDesc& F, int look) {
    F.uw = 0; F.dark = 0; F.vd = 0; F.cloudy = 0; F.cloudTint = 0; F.storm = 0; F.stars = F.cool = F.moon = F.skyKind = 0; F.dim = F.bolt = 0;
    switch (look) {
    case 1: F.fogCol = V(.60f, .87f, .93f); F.skyTop = V(.07f, .38f, .82f); F.fogD = 340; F.amb = .46f; F.skyKind = SKY_DAY; break;   // a bright beach day
    case 2: F.fogCol = V(.70f, .72f, .36f); F.skyTop = V(.34f, .62f, .42f); F.fogD = 180; F.amb = .44f; F.skyKind = SKY_MANGO; break;   // gold-green morning haze
    case 3: F.fogCol = V(1.0f, .60f, .24f); F.skyTop = V(.25f, .09f, .32f); F.fogD = 300; F.amb = .44f; F.stars = .9f; F.skyKind = SKY_MACKEREL; break;   // goochie: a warm sunset, the first stars out up top; honey and rose, so it's not the volcano's red
    case 7: F.fogCol = V(.11f, .22f, .46f); F.skyTop = V(.02f, .04f, .17f); F.fogD = 300; F.amb = .30f; F.stars = 1; F.cool = 1; F.moon = 1; F.skyKind = SKY_NIGHT; break;   // goochie: Canopy King, night and blueish
    case 4: F.fogCol = V(.46f, .50f, .53f); F.skyTop = V(.28f, .31f, .36f); F.fogD = 190; F.amb = .34f; F.cloudy = .9f; F.storm = 1; break;   // goochie: grey, cloudy and raining
    case 5: F.fogCol = V(.33f, .085f, .025f); F.skyTop = V(.10f, .018f, .012f); F.fogD = 230; F.amb = .38f; F.skyKind = SKY_ASH; break;   // goochie: reddish orange, no sunset, ash clouds, and darker than the ground so the lava and rock stand out
    case 6: F.fogCol = V(.07f, .13f, .36f); F.skyTop = V(.05f, .04f, .18f); F.fogD = 200; F.amb = .34f; F.cool = 1; break;   // goochie: a cave now, no sky
    default: break;
    }
}

struct JLook { float scroll, time; vec3 cam; };

// a ground strip: rows fixed in the scrolling map (so features slide toward you without swimming), columns at xs.
// hf(x, m): height at map z m; cf(x, m, y): colour
struct JV { vec3 p, n, c; };
template<class HF, class CF> static void jGround(std::vector<Vtx>& o, const JLook& L, const float* xs, int nx, HF hf, CF cf, int m = M_LIT, float S = 5) {
    float mz0 = floorf((-430 - L.scroll) / S) * S, mz1 = L.cam.z + 6 - L.scroll; static std::vector<JV> ra, rb; ra.resize(nx); rb.resize(nx);
    auto fill = [&](std::vector<JV>& r, float mz) { for (int i = 0; i < nx; i++) {   // each corner worked out once, shared by the four squares round it
        float x = xs[i], y = hf(x, mz); const float e = .6f; JV& v = r[i]; v.p = V(x, y, mz + L.scroll);
        vec3 dx = V(2 * e, hf(x + e, mz) - hf(x - e, mz), 0), dz = V(0, hf(x, mz + e) - hf(x, mz - e), 2 * e);
        v.n = norm(cross(dz, dx)); v.c = cf(x, mz, y); } };
    fill(ra, mz0);
    for (float mz = mz0; mz < mz1; mz += S) { fill(rb, mz + S);
        for (int i = 0; i + 1 < nx; i++) { const JV* q[6] = { &ra[i], &ra[i + 1], &rb[i + 1], &ra[i], &rb[i + 1], &rb[i] }; for (const JV* v : q) vtxN(o, v->p, v->n, v->c, m); }
        ra.swap(rb); }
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

// a glowing crystal: a six-sided shaft that widens to its shoulder and ends in a point, every facet its own brightness,
// dark at the root and bright at the tip
static void jCrystal(std::vector<Vtx>& o, vec3 b, vec3 dir, float h, float r, vec3 col, u32 seed) {
    dir = norm(dir); vec3 U = norm(cross(dir, fabsf(dir.y) < .9f ? V(0, 1, 0) : V(1, 0, 0))), W = cross(dir, U); float tw = (seed % 13) * .5f;
    vec3 tip = b + dir * h + U * (r * .25f), hot = mix(col, V(1, 1, 1), .45f);
    for (int i = 0; i < 6; i++) {
        float a0 = tw + i * PI / 3, a1 = a0 + PI / 3, s = .38f + .62f * hashf(seed, i, 77);
        vec3 d0 = U * cosf(a0) + W * sinf(a0), d1 = U * cosf(a1) + W * sinf(a1), n = norm(d0 + d1);
        vec3 p0 = b + d0 * (r * .7f), p1 = b + d1 * (r * .7f), q0 = b + dir * (h * .7f) + d0 * r, q1 = b + dir * (h * .7f) + d1 * r;
        vec3 cb = col * (.22f * s), cs = col * (.85f * s), ct = hot * (.45f + .5f * s);
        vtxN(o, p0, n, cb, M_EMIT); vtxN(o, p1, n, cb, M_EMIT); vtxN(o, q1, n, cs, M_EMIT); vtxN(o, p0, n, cb, M_EMIT); vtxN(o, q1, n, cs, M_EMIT); vtxN(o, q0, n, cs, M_EMIT);
        vtxN(o, q0, n, cs * 1.15f, M_EMIT); vtxN(o, q1, n, cs * 1.15f, M_EMIT); vtxN(o, tip, n, ct, M_EMIT); }
}

// Palm Beach's pools: 0 sand .. 1 a pool, at x and map z m. lagoonWet: is there water anywhere round a foot `r` wide?
static float lagoonPool(float x, float m) { return smooth(.58f, .72f, cnNoise(x * .055f + 11, m * .028f)) * (1 - smooth(22, 30, fabsf(x))); }
static bool lagoonWet(float x, float m, float r) { for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (lagoonPool(x + i * r, m + j * r) > .03f) return true; return false; }

// ---- the looks
static void drawJungleLook(FrameDesc& F, int look, float scroll, float time, vec3 cam) {
    std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow; JLook L = { scroll, time, cam };
    const float SY = SEA_Y;
    switch (look) {
    case 1: {   // PALM BEACH LAGOON (goochie: sand, not sea): a rippled sand floor down the middle, oasis-style clear turquoise
                // pools in it, starfish, shells, sand dollars and coconuts lying about; palms, stilt huts and jungle hills each side
        auto pool = [&](float x, float m) { return lagoonPool(x, m); };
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
        jEach(L, 9, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { if (jr(k, sd, 1) < .15f) continue; float x = sd * (26 + jr(k, sd, 2) * 10);
            float hr = jr(k, sd, 4), h = hr < .3f ? 7 + hr * 13 : hr < .75f ? 12 + (hr - .3f) * 15 : 20 + (hr - .75f) * 28;   // goochie: varied heights: stubby young ones, middling ones, a few that tower
            const float pz = z + jr(k, sd, 3) * 5; while (fabsf(x) < 32 && lagoonWet(x, pz - scroll, 1.8f)) x += sd * 1.0f;   // goochie: never standing in a pool, up onto the sand instead
            jPalm(o, V(x, hf(x, pz - scroll) - .3f, pz), h, (.3f + jr(k, sd, 5) * .2f) * tmin(1.0f, 17 / h), (sd > 0 ? PI : 0) + (jr(k, sd, 6) - .5f) * .8f, time, (u32)(k * 7 + sd + 50)); } });
        // goochie: no tall round-topped trees here, a palm grove up the hills instead, leaning every which way
        jEach(L, 13, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) for (int j = 0; j < 2; j++) { int q = sd * (j + 2); float x = sd * (42 + j * 24 + jr(k, q, 7) * 22), zz = z + (jr(k, q, 8) - .5f) * 10;
            jPalm(o, V(x, hf(x, zz - scroll) - .4f, zz), 9 + jr(k, q, 9) * jr(k, q, 12) * 12 + jr(k, q, 9) * 14, .12f + jr(k, q, 10) * .3f, jr(k, q, 11) * 6.28f, time, (u32)(k * 11 + q + 90)); } });
        jEach(L, 110, [&](int k, float z) { float sd = (k & 1) ? 1.0f : -1.0f, x = sd * 23;   // a hut on stilts out over the shallows
            for (int i = 0; i < 4; i++) limb(o, JI, V(x + (i & 1 ? 2.2f : -2.2f), SY - 1.5f, z + (i & 2 ? 2.2f : -2.2f)), V(x + (i & 1 ? 2.2f : -2.2f), SY + 3.2f, z + (i & 2 ? 2.2f : -2.2f)), .18f, .18f, V(.42f, .3f, .2f));
            box(o, JI, V(x, SY + 3.3f, z), V(3.2f, .2f, 3.2f), V(.55f, .4f, .26f)); box(o, JI, V(x, SY + 5, z), V(2.3f, 1.6f, 2.3f), V(.72f, .56f, .34f));
            spike(o, JI, V(x, SY + 6.5f, z), V(x, SY + 10.5f, z), 4.2f, 9, V(.86f, .72f, .38f)); box(o, JI, V(x - sd * 2.32f, SY + 4.6f, z), V(.05f, .9f, .7f), V(.15f, .1f, .08f)); });
        jEach(L, 70, [&](int k, float z) { float sd = (k & 1) ? -1.0f : 1.0f; drawStack(o, V(sd * (16 + jr(k, 0, 9) * 3), SY, z + 20), 3 + jr(k, 1, 9) * 3, (u32)k * 13 + 5); });
        break; }
    case 2: {   // VINE RIVER GORGE: a green river, steep mossy banks, giant trees meeting overhead, vines hanging, sun shafts
        auto wf = [&](float x, float m) { return SY + .08f * sinf(x * .3f + m * .2f + time); };
        // goochie: the waterline winds in and out in little coves and points, each bank its own way: deep green thins to pale
        // shallows and a lapping edge of foam, then wet mud, sand and moss as the bank rises
        auto shore = [&](float x, float m) { float s = x < 0 ? 9.0f : 0.0f; return 15.5f + (cnNoise(m * .035f + s, 1.5f) - .5f) * 10 + (cnNoise(m * .12f + s, 4.5f) - .5f) * 4; };
        auto wc = [&](float x, float m, float y) { (void)y; float n = cnNoise(x * .08f, (m - time * 8) * .04f), e = fabsf(x) - shore(x, m) + (cnNoise(x * .3f, m * .2f) - .5f) * 2;
            vec3 c = mix(mix(V(.10f, .32f, .26f), V(.22f, .52f, .40f), n), V(.44f, .62f, .42f), smooth(-6.5f, -.8f, e) * .8f);
            return mix(c, V(.80f, .92f, .80f), smooth(-2.2f, -.7f, e + .7f * sinf(time * 1.4f + m * .25f)) * .5f); };
        float XW[25]; for (int i = 0; i < 25; i++) XW[i] = -24.0f + i * 2; jGround(o, L, XW, 25, wf, wc, M_LIT, 4);
        auto hf = [&](float x, float m) { float ax = fabsf(x), e = ax - shore(x, m); return SY - 1.5f + smooth(-7, 3, e) * 2.2f + smooth(1.5f, 15, e) * 11 + smooth(15, 58, e) * 10 + (cnNoise(m * .03f, ax * .05f + (x < 0 ? 3 : 0)) * 5 + cnNoise(m * .11f, ax * .14f) * 1.6f) * smooth(3, 16, e); };
        auto cf = [&](float x, float m, float y) { float ax = fabsf(x), n = cnNoise(x * .22f, m * .16f); vec3 mud = V(.27f, .24f, .15f), sand = V(.52f, .46f, .28f), moss = mix(mix(V(.30f, .50f, .19f), V(.19f, .39f, .15f), n), V(.16f, .34f, .14f), smooth(32, 72, ax));
            return mix(mix(mud, sand, smooth(SY - .2f, SY + .5f, y)), moss, smooth(SY + .4f, SY + 2.4f, y + (n - .5f) * 1.8f)); };
        float XR[] = { 8, 10, 12, 14, 16, 18, 20, 22, 25, 29, 35, 45, 66, 100, 170 }, XL[15]; for (int i = 0; i < 15; i++) XL[i] = -XR[14 - i];
        jGround(o, L, XL, 15, hf, cf, M_LIT, 4); jGround(o, L, XR, 15, hf, cf, M_LIT, 4);
        jEach(L, 4.5f, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { if (z < -230) continue; float kind = jr(k, sd, 30), m = z - scroll, sh = shore((float)sd, m);   // things along the water's edge
            if (kind < .34f) { float x = sd * (sh + (jr(k, sd, 31) - .6f) * 3), r = .5f + jr(k, sd, 32) * 1.1f; vec3 st = mix(V(.40f, .42f, .36f), V(.30f, .40f, .24f), jr(k, sd, 33));   // mossy rocks, half in the water
                ellip(o, xfAt(V(x, SY + r * .15f, z)), V(0, 0, 0), V(r * 1.3f, r * .8f, r), 7, 4, st, st * .55f); ellip(o, xfAt(V(x + sd * r, SY + .1f, z + r * 1.4f)), V(0, 0, 0), V(r * .6f, r * .45f, r * .6f), 6, 3, st * .9f, st * .5f); }
            else if (kind < .72f) { for (int q = 0; q < 5; q++) { float a = q * 1.3f + k, x = sd * (sh - .4f) + cosf(a) * .8f, h = 1.6f + jr(k, q, 34) * 1.8f, sw = sinf(time * 1.2f + k + q) * .2f;   // reeds
                vec3 p = V(x, SY - .3f, z + sinf(a) * .9f); limb(o, JI, p, p + V(cosf(a) * .35f + sw, h, 0), .05f, .05f, V(.36f, .56f, .22f)); if (q < 2) limb(o, JI, p + V((cosf(a) * .35f + sw) * .9f, h * .9f, 0), p + V((cosf(a) * .35f + sw) * 1.1f, h * 1.15f, 0), .13f, .13f, V(.40f, .25f, .13f)); } } } });
        jEach(L, 15, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { float x = sd * (25 + jr(k, sd, 1) * 14);
            jTree(o, V(x, hf(x, z - scroll) - .5f, z + jr(k, sd, 2) * 6), 32 + jr(k, sd, 3) * 10, 1.5f + jr(k, sd, 4) * .5f, V(-sd * (4 + jr(k, sd, 5) * 6), 0, 0), (u32)(k * 5 + sd + 3), V(.17f, .40f, .15f));
            float bx = sd * (shore((float)sd, z + 4 - scroll) + 2.5f + jr(k, sd, 6) * 4); jBush(o, V(bx, hf(bx, z + 4 - scroll) - .2f, z + 4), 1.4f, V(.24f, .5f, .2f), (u32)k); } });
        jEach(L, 6, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { if (jr(k, sd, 7) < .35f) continue; jVine(o, V(sd * (9 + jr(k, sd, 8) * 12), SY + 36, z), 20 + jr(k, sd, 9) * 14, time, (u32)(k * 3 + sd)); } });
        jEach(L, 22, [&](int k, float z) { float x = (jr(k, 0, 10) - .5f) * 40; if (z > -10) return; beam(g, V(x, SY + 34, z), V(x + 7, SY, z + 4), 3.5f, V(.95f, 1, .7f), .32f, cam, G_SHAFT); });
        for (int i = 0; i < 40; i++) { float z = -10 - jr(i, 0, 11) * 140, x = (jr(i, 1, 11) - .5f) * 34; if (jr(i, 2, 11) < .5f) continue; sprite(g, V(x, SY + .1f, z), .5f, G_SOFT, V(.9f, 1, .8f), .25f + .2f * sinf(time * 5 + i)); }   // glints on the water
        break; }
    case 3: case 7: {   // ABOVE THE CANOPY: a rolling carpet of treetops, flowering ones here and there, emergent giants, mist, far mountains
        // goochie: 7 is the same place by night for Canopy King: everything steeped in moonlit blue
        const bool night = look == 7; auto tn = [&](vec3 c) { return night ? V(c.x * .38f + .01f, c.y * .62f, c.z * 1.05f + .12f) : c; };
        const vec3 GR[4] = { { .20f, .46f, .18f }, { .26f, .54f, .20f }, { .16f, .38f, .17f }, { .30f, .50f, .16f } }, FLW[3] = { { .95f, .45f, .65f }, { 1, .62f, .25f }, { .95f, .85f, .3f } };
        jEach(L, 9, [&](int k, float z) { for (int j = -12; j <= 12; j++) { float x = j * 9 + (jr(k, j, 1) - .5f) * 5, zz = z + (jr(k, j, 2) - .5f) * 5, r = 5.5f + jr(k, j, 3) * 3;
            float hv = jr(k, j, 4); vec3 c = tn(hv < .08f ? FLW[(int)(jr(k, j, 5) * 3) % 3] : GR[(int)(hv * 4) % 4]);
            ellip(o, xfAt(V(x, SY - 5.5f + jr(k, j, 6) * 2.5f, zz)), V(0, 0, 0), V(r, r * .65f, r * .9f), 8, 4, c, c * .55f); } });
        jEach(L, 38, [&](int k, float z) { float sd = (k & 1) ? 1.0f : -1.0f, x = sd * (16 + jr(k, 0, 7) * 45); vec3 b = V(x, SY - 8, z);   // an emergent giant: bare trunk, an umbrella crown high above
            limb(o, JI, b, b + V(0, 22, 0), 1.1f, 1.1f, tn(V(.6f, .56f, .5f))); for (int i = 0; i < 4; i++) { float a = i * 1.57f + k; limb(o, JI, b + V(0, 19, 0), b + V(cosf(a) * 6, 24, sinf(a) * 5), .35f, .35f, tn(V(.55f, .5f, .45f))); }
            ellip(o, xfAt(b + V(0, 25, 0)), V(0, 0, 0), V(10, 2.6f, 8), 10, 5, tn(V(.24f, .5f, .22f)), tn(V(.14f, .32f, .14f)) * (night ? .6f : 1.0f)); });
        jEach(L, 16, [&](int k, float z) { for (int j = 0; j < 3; j++) { float x = (jr(k, j, 8) - .5f) * 140; sprite(g, V(x, SY - 1 + jr(k, j, 9) * 2, z), 9 + jr(k, j, 10) * 8, G_SOFT, night ? V(.30f, .50f, 1) : V(1, .66f, .42f), night ? .05f : .10f); } });   // mist lying on the leaves, warm in the sunset
        // goochie: light layers of mist over the treetops at night: long flat banks at three heights, drifting sideways, the crowns poking through
        if (night) jEach(L, 9, [&](int k, float z) { if (z > -4) return; float nearK = smooth(-4, -30, z); for (int j = 0; j < 3; j++) { if (jr(k, j, 20) < .2f) continue;
            float x = (jr(k, j, 21) - .5f) * 170 + sinf(time * .12f + k * 1.7f + j) * 9, w = 38 + jr(k, j, 22) * 46, y = SY - .5f + j * 2.2f + jr(k, j, 23) * 1.4f;
            beam(g, V(x - w, y, z), V(x + w, y + (jr(k, j, 24) - .5f) * 2, z), 2.8f + jr(k, j, 25) * 2, V(.30f + .04f * jr(k, j, 26), .44f + .04f * jr(k, j, 27), .74f), (.42f - j * .10f) * nearK, cam, G_MIST); } });
        if (night) for (int i = 0; i < 5; i++) { float x = -160 + i * 80 + (i & 1) * 20; spike(o, JI, V(x, SY - 12, -400), V(x + 8, SY + 50 + (i % 3) * 18, -405), 55, 10, V(.08f, .14f, .32f), M_LIT, false); }   // blue mountains far away
        else {   // goochie: no mountains by day, only the island's volcano far off: tiny, a flat dusky shape and nothing more
            const vec3 b = V(150, SY - 3, -235), n = V(0, 0, 1), c = V(.20f, .06f, .14f); const int NU = 12;
            auto hw = [](float u) { float w = 1 - u; return 4.6f + 9 * w + 27 * w * w * w; };
            auto q4 = [&](vec3 p, vec3 q, vec3 r, vec3 s) { vtxN(o, p, n, c, M_EMIT); vtxN(o, q, n, c, M_EMIT); vtxN(o, r, n, c, M_EMIT); vtxN(o, p, n, c, M_EMIT); vtxN(o, r, n, c, M_EMIT); vtxN(o, s, n, c, M_EMIT); };
            for (int i = 0; i < NU; i++) { float u0 = i / (float)NU, u1 = (i + 1) / (float)NU, y0 = u0 * 30, y1 = u1 * 30; q4(b + V(-hw(u0) * 1.12f, y0, 0), b + V(hw(u0), y0, 0), b + V(hw(u1), y1, 0), b + V(-hw(u1) * 1.12f, y1, 0)); }
            q4(b + V(-hw(0) * 1.5f, -14, 0), b + V(hw(0) * 1.35f, -14, 0), b + V(hw(0), 0, 0), b + V(-hw(0) * 1.12f, 0, 0));   // its foot, down behind the treetops
            static const float RX[6] = { -5.15f, -3.6f, -1.2f, 1.4f, 3.4f, 4.6f }, RY[6] = { 1.3f, 2.0f, .3f, .2f, 1.1f, .5f };   // the dip of the crater
            for (int i = 0; i < 5; i++) q4(b + V(RX[i], 30, 0), b + V(RX[i + 1], 30, 0), b + V(RX[i + 1], 30 + RY[i + 1], 0), b + V(RX[i], 30 + RY[i], 0)); }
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
        // goochie: an uneven shore, and here and there a side river running off from the main one through its own little valley.
        // edge(): how far onto land a spot is (below 0: lava). The lava cools to dark crust before it meets the rock, so the two melt together
        auto shore = [&](float x, float m) { float s = x < 0 ? 9.0f : 0.0f; return 13 + (cnNoise(m * .04f + s, 1.5f) - .5f) * 8 + (cnNoise(m * .13f + s, 4.5f) - .5f) * 4; };
        auto edge = [&](float x, float m) { float ax = fabsf(x), e = ax - shore(x, m); if (ax < 6 || ax > 105) return e;
            int sd = x < 0 ? 0 : 1; float t = m + (ax - 10) * .75f - 4 * sinf(ax * .11f + sd * 2); int k = (int)floorf(t / 62); if (jr(k, sd, 60) < .3f) return e;
            float c = (k + .5f) * 62 + (jr(k, sd, 61) - .5f) * 24, w = (4.6f + 1.3f * sinf(ax * .3f + k)) * (1 - smooth(50, 100, ax)) - smooth(60, 100, ax) * 6;
            return tmin(e, fabsf(t - c) * .8f - w); };
        auto lf = [&](float x, float m) { (void)x; (void)m; return SY - .25f; };
        auto lc = [&](float x, float m, float y) { (void)y; float n = cnNoise(x * .18f, (m - time * 7) * .05f), n2 = cnNoise(x * .5f + 3, (m - time * 9) * .15f); float k = smooth(.35f, .75f, n * .7f + n2 * .3f);
            float heat = smooth(-.2f, -6.0f, edge(x, m) + (cnNoise(x * .35f, m * .25f) - .5f) * 4);
            vec3 hot = mix(V(.42f, .07f, .02f), mix(V(1, .42f, .08f), V(1, .85f, .35f), n2), k);
            return mix(V(.085f, .045f, .045f), mix(V(.60f, .13f, .02f), hot, smooth(.4f, 1, heat)), smooth(.02f, .6f, heat)); };
        auto hf = [&](float x, float m) { float ax = fabsf(x), e = edge(x, m); return SY - 1.4f + smooth(-4, 2.5f, e) * 1.9f
            + (2.5f + smooth(20, 110, ax) * 13 + cnNoise(m * .05f, ax * .1f) * 3 + fabsf(sinf(m * .09f + ax * .2f)) * 1.6f) * smooth(.5f, 8.5f, e); };
        auto cf = [&](float x, float m, float y) { (void)y; float n = cnNoise(x * .3f, m * .25f); vec3 rock = mix(V(.17f, .14f, .15f), V(.26f, .22f, .22f), cnNoise(x * .1f, m * .1f));
            float e = edge(x, m) + (n - .5f) * 5; return mix(mix(rock, V(.36f, .11f, .06f), smooth(7, 1, e) * .8f), V(.12f, .06f, .06f), smooth(1.6f, -.8f, e) * .8f); };   // baked red near the lava, then the same dark crust it cools to
        const float XA[23] = { 5, 7, 9, 11, 13, 15, 17, 19, 22, 25, 28, 31, 35, 39, 43, 48, 54, 61, 70, 82, 100, 130, 170 }; float XL[23], XW[41];
        for (int i = 0; i < 23; i++) XL[i] = -XA[22 - i];
        for (int i = 0; i < 20; i++) { XW[i] = -XA[19 - i]; XW[40 - i] = XA[19 - i]; } XW[20] = 0;
        jGround(o, L, XW, 41, lf, lc, M_EMIT, 3.5f); jGround(o, L, XL, 23, hf, cf, M_LIT, 3.5f); jGround(o, L, XA, 23, hf, cf, M_LIT, 3.5f);
        jEach(L, 16, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { if (jr(k, sd, 1) < .3f) continue; float x = sd * (19 + jr(k, sd, 2) * 40); if (edge(x, z - scroll) < 2) continue; vec3 b = V(x, hf(x, z - scroll) - .3f, z);   // charred trees
            float h = 7 + jr(k, sd, 3) * 7; limb(o, JI, b, b + V(sd * .8f, h, 0), .4f, .4f, V(.08f, .07f, .07f));
            for (int i = 0; i < 3; i++) { float a = i * 2.1f + k; vec3 p0 = b + V(sd * .8f * (.5f + i * .15f), h * (.5f + i * .15f), 0); limb(o, JI, p0, p0 + V(cosf(a) * 2.5f, 2.2f, sinf(a) * 1.5f), .15f, .15f, V(.1f, .08f, .08f)); } } });
        jEach(L, 30, [&](int k, float z) { float sd = (k & 1) ? 1.0f : -1.0f, x = sd * (20 + jr(k, 0, 4) * 22); if (edge(x, z - scroll) < 1.5f) return; vec3 b = V(x, hf(x, z - scroll), z);   // a smoking vent
            sprite(g, b + V(0, .5f, 0), 3, G_SOFT, V(1, .4f, .1f), .6f);
            for (int i = 0; i < 7; i++) { float f = fmodf(time * .25f + i / 7.0f + k * .13f, 1.0f); sphere(o, b + V(sinf(i + time) * f * 2, f * 22, -f * 4), (.8f + f * 3.5f) * smooth(0, .15f, f), mix(V(.12f, .1f, .1f), V(.3f, .27f, .27f), f), M_LIT); } });
        // goochie: a real volcano ahead, not a pyramid: flanks that sweep up steeper and steeper to a wide broken crater, ridges and
        // gullies down them, lava spilling over the rim and winding down, a fountain of it out of the top. Near enough to show through the haze
        { const vec3 vb = V(14, SY - 4, -215); const float VH = 70;
          auto P = [&](float a, float u) { float ca = cosf(a), sa = sinf(a), gully = cnNoise(ca * 5 + 20, sa * 5 + 9 + u * .8f) - .5f, lump = cnNoise(ca * 11 + 3, sa * 11 + 30 + u * 5) - .5f;
              float w = 1 - u, r = 17 + 20 * w + 62 * w * w * w; r *= 1 + gully * (.30f + .25f * w) + lump * .12f;
              float rim = (cnNoise(ca * 4 + 40, sa * 4 + 40) - .5f) * 13 + (cnNoise(ca * 12 + 7, sa * 12 + 7) - .5f) * 5;   // the broken edge of the crater
              return vb + V(ca * r, VH * u + rim * smooth(.72f, 1, u), sa * r); };
          const int NA = 44, NU = 13; static JV ring[2][NA + 1];
          for (int j = 0; j <= NU; j++) { JV* r = ring[j & 1]; float u = j / (float)NU; for (int i = 0; i <= NA; i++) { float a = -.35f + (PI + .7f) * i / NA; vec3 p = P(a, u);
                  vec3 n = norm(cross(P(a, u + .02f) - P(a, u - .02f), P(a + .03f, u) - P(a - .03f, u))); if (n.x * cosf(a) + n.z * sinf(a) < 0) n = n * -1.0f;
                  float s = cnNoise(cosf(a) * 9 + 5, u * 9 + sinf(a) * 9); r[i].p = p; r[i].n = n; r[i].c = mix(mix(V(.20f, .14f, .14f), V(.40f, .29f, .27f), s), V(.80f, .24f, .07f), smooth(.80f, 1, u) * .75f); }   // the rim glows with what's inside
              if (j) { JV* q = ring[(j - 1) & 1]; for (int i = 0; i < NA; i++) { const JV* v[6] = { &q[i], &q[i + 1], &r[i + 1], &q[i], &r[i + 1], &r[i] }; for (const JV* k : v) vtxN(o, k->p, k->n, k->c, M_LIT); } } }
          static const float SA[5] = { 1.05f, 1.62f, 2.25f, .45f, 2.85f }, SL[5] = { .62f, .06f, .38f, .50f, .58f };   // lava streams: where round the rim, how far down they get (u)
          for (int s = 0; s < 5; s++) { const int NS = 16; vec3 pl, pr; for (int i = 0; i <= NS; i++) { float f = i / (float)NS, u = 1 - f * (1 - SL[s]), a = SA[s] + (sinf(f * 7 + s * 2) * .09f + (cnNoise(f * 6, s * 5.0f) - .5f) * .22f) * f, w = (.055f + .02f * sinf(f * 11 + s)) * (1 - .55f * f) * (f > .85f ? (1 - f) / .15f : 1.0f);
                  vec3 out = V(cosf(a), .5f, sinf(a)) * 2.4f, L2 = P(a - w, u) + out, R2 = P(a + w, u) + out;
                  if (i) { float hot = .5f + .5f * sinf(f * 16 - time * 1.6f + s); vec3 c = mix(mix(V(1, .30f, .05f), V(1, .66f, .20f), hot), V(.62f, .09f, .02f), f * .7f); vec3 n = V(0, 0, 1);
                      vtxN(o, pl, n, c, M_EMIT); vtxN(o, pr, n, c, M_EMIT); vtxN(o, R2, n, c, M_EMIT); vtxN(o, pl, n, c, M_EMIT); vtxN(o, R2, n, c, M_EMIT); vtxN(o, L2, n, c, M_EMIT); }
                  pl = L2; pr = R2; } }
          vec3 top = vb + V(0, VH, 0); sprite(g, top, 17, G_SOFT, V(1, .36f, .08f), .55f); sprite(g, top + V(0, 1, 0), 8, G_SOFT, V(1, .7f, .25f), .5f);
          for (int i = 0; i < 46; i++) { float T = 2.2f + jr(i, 0, 70), t = fmodf(time + jr(i, 1, 70) * T, T), a = jr(i, 2, 70) * 6.28f, sp = 3 + jr(i, 3, 70) * 9, y = (17 + jr(i, 4, 70) * 13) * t - 11 * t * t;   // the fountain
              sprite(g, top + V(cosf(a) * sp * t, y, sinf(a) * sp * t), .9f + .6f * jr(i, 5, 70), G_SOFT, mix(V(1, .75f, .30f), V(1, .22f, .04f), t / T), 1 - t / T * .6f); }
          for (int i = 0; i < 12; i++) { float f = fmodf(time * .08f + i / 12.0f, 1.0f); sprite(g, vb + V(f * 28, VH + 4 + f * 52, 0), 9 + f * 25, G_SOFT, mix(V(.9f, .30f, .10f), V(.40f, .13f, .12f), f), .22f * smooth(0, .1f, f) * (1 - f)); } }   // its plume, lit from below
        for (int i = 0; i < 160; i++) { float x = (jr(i, 0, 5) - .5f) * 90, z = -5 - jr(i, 1, 5) * 200, f = fmodf(time * (.3f + jr(i, 2, 5) * .4f) + jr(i, 3, 5), 1.0f);   // embers rising
            sprite(g, V(x + sinf(time * 2 + i) * 1.5f, SY + f * 28, z), .22f + .2f * jr(i, 4, 5), G_SOFT, mix(V(1, .9f, .4f), V(1, .3f, .05f), f), 1 - f); }
        for (int i = 0; i < 5; i++) jLight(F, V(0, SY + 2, -i * 30.0f), 34, V(1, .4f, .1f) * 1.6f);
        break; }
    case 6: {   // CRYSTAL GROTTO (goochie's cave pictures): a river through a great dark cave, glowing crystals crowding both banks
                // and hanging from the roof among the stalactites, teal light at the far end, sparkles drifting in the air
        const vec3 CC[5] = { { .60f, .22f, 1 }, { .95f, .28f, .85f }, { .42f, .30f, 1 }, { .20f, .75f, .92f }, { .75f, .26f, 1 } };
        auto wf = [&](float x, float m) { return SY + .05f * sinf(x * .4f + m * .3f + time * .8f); };
        auto shore = [&](float x, float m) { float s = x < 0 ? 9.0f : 0.0f; return 16 + (cnNoise(m * .035f + s, 1.5f) - .5f) * 10 + (cnNoise(m * .12f + s, 4.5f) - .5f) * 4; };
        auto wc = [&](float x, float m, float y) { (void)y; float n = cnNoise(x * .06f, m * .06f), n2 = .5f + .5f * sinf(x * .11f + m * .045f + n * 5), e = fabsf(x) - shore(x, m);   // goochie: purple and blue water, in swirling bands
            vec3 c = mix(mix(V(.16f, .06f, .30f), V(.30f, .12f, .48f), n), mix(V(.06f, .14f, .48f), V(.10f, .32f, .70f), n), smooth(.3f, .7f, n2));
            c = mix(c, V(.08f, .52f, .58f), smooth(.55f, .85f, cnNoise(x * .10f + 7, (m - time * 5) * .035f)) * .7f);   // teal running through it
            return mix(c, V(.22f, .66f, .74f), smooth(-4.5f, -.5f, e) * .55f); };
        float XW[25]; for (int i = 0; i < 25; i++) XW[i] = -26.4f + i * 2.2f; jGround(o, L, XW, 25, wf, wc, M_LIT, 4);
        auto hf = [&](float x, float m) { float ax = fabsf(x), e = ax - shore(x, m); return SY - 1.5f + smooth(-7, 2.5f, e) * 2.4f + smooth(2, 26, e) * 9 + (cnNoise(m * .06f, ax * .09f + (x < 0 ? 3 : 0)) * 4 + cnNoise(m * .19f, ax * .22f) * 1.6f) * smooth(1, 10, e); };
        auto cf = [&](float x, float m, float y) { (void)y; float n = cnNoise(x * .15f, m * .12f); return mix(mix(V(.17f, .15f, .36f), V(.33f, .19f, .50f), n), V(.12f, .34f, .46f), smooth(4, -1, fabsf(x) - shore(x, m)) * .7f); };
        float XR[] = { 8, 10, 12, 14, 16, 18, 20, 23, 26, 30, 35, 42, 52, 66 }, XL[14]; for (int i = 0; i < 14; i++) XL[i] = -XR[13 - i];
        jGround(o, L, XL, 14, hf, cf, M_LIT, 4); jGround(o, L, XR, 14, hf, cf, M_LIT, 4);
        // the cave itself: a lumpy vault over the river, from one bank to the other
        auto wall = [&](float a, float m) { float R = 1 + (cnNoise(a * 2.2f + 3, m * .03f) - .5f) * .40f + (cnNoise(a * 6 + 1, m * .10f) - .5f) * .22f; return V(cosf(a) * 46 * R, SY - 4 + sinf(a) * 40 * R, m); };
        { const int NA = 25; const float S = 6; static JV r0[NA], r1[NA]; float mz0 = floorf((-430 - scroll) / S) * S, mz1 = cam.z + 8 - scroll;
          auto fill = [&](JV* r, float m) { for (int i = 0; i < NA; i++) { float a = -.05f + (PI + .1f) * i / (NA - 1); vec3 p = wall(a, m); r[i].p = V(p.x, p.y, m + scroll);
              vec3 n = norm(cross(wall(a + .03f, m) - wall(a - .03f, m), wall(a, m + 1) - wall(a, m - 1))); if (n.x * p.x + n.y * (p.y - SY) > 0) n = n * -1.0f; r[i].n = n;
              float q = cnNoise(a * 6 + 1, m * .10f); r[i].c = mix(V(.30f, .17f, .50f), V(.10f, .10f, .28f), smooth(.25f, .75f, q)); } };
          fill(r0, mz0);
          for (float m = mz0; m < mz1; m += S) { fill(r1, m + S); for (int i = 0; i + 1 < NA; i++) { const JV* q[6] = { &r0[i], &r0[i + 1], &r1[i + 1], &r0[i], &r1[i + 1], &r1[i] }; for (const JV* v : q) vtxN(o, v->p, v->n, v->c, M_LIT); }
              memcpy(r0, r1, sizeof r0); } }
        jEach(L, 5, [&](int k, float z) { for (int j = 0; j < 5; j++) { if (jr(k, j, 1) < .3f) continue;   // stalactites, long at the sides and short over the river; some are crystal
            float a = .45f + jr(k, j, 2) * (PI - .9f), m = z + jr(k, j, 3) * 5 - scroll; vec3 p = wall(a, m); p.z = m + scroll; if (p.z > -4) continue;
            float side = smooth(8, 30, fabsf(p.x)), h = (4 + jr(k, j, 4) * 7) * (1 + side * .9f), r = .7f + jr(k, j, 5) * 1.1f; p.y += 1.5f;
            if (jr(k, j, 6) < .42f) { vec3 c = CC[(int)(jr(k, j, 7) * 5) % 5]; for (int q = 0; q < 3; q++) { float b = q * 2.1f + k; jCrystal(o, p + V(cosf(b) * r * .8f, 0, sinf(b) * r * .8f), V(cosf(b) * .16f, -1, sinf(b) * .16f), h * (q ? .55f : .9f), r * (q ? .4f : .55f), c, (u32)(k * 9 + j * 3 + q)); }
                sprite(g, p - V(0, h * .6f, 0), h * .7f, G_SOFT, c, .10f); }
            else spike(o, JI, p, p - V(0, h, 0), r, 6, mix(V(.20f, .15f, .42f), V(.34f, .18f, .50f), jr(k, j, 8)), M_LIT, false); } });
        jEach(L, 11, [&](int k, float z) { for (int sd = -1; sd <= 1; sd += 2) { if (jr(k, sd, 10) < .15f) continue; float m = z - scroll, x = sd * (shore((float)sd, m) + 3 + jr(k, sd, 11) * 11);   // the big clusters on the banks
            vec3 b = V(x, hf(x, m) - .6f, z), c = CC[(int)(jr(k, sd, 12) * 5) % 5]; float H = 5 + jr(k, sd, 13) * 8; int n = z < -200 ? 4 : 8;
            jCrystal(o, b, V(-sd * .12f, 1, .1f), H, H * .15f, c, (u32)(k * 5 + sd + 2));
            for (int q = 0; q < n; q++) { float a = q * 2.4f + k, u = .35f + jr(k, q * 2 + (sd > 0), 14) * .45f; jCrystal(o, b + V(cosf(a), 0, sinf(a)) * (H * .16f), V(cosf(a) * .75f, 1, sinf(a) * .75f), H * u, H * u * .16f, q % 4 == 3 ? CC[(k + q) & 3] : c, (u32)(k * 31 + q * 7 + sd)); }
            sprite(g, b + V(0, H * .5f, 0), H * 1.1f, G_SOFT, c, .15f); if (((k + (sd > 0)) & 1) && z > -95 && z < 10) jLight(F, b + V(-sd * 2.0f, H * .7f, 1), 22, c * .9f); } });
        jEach(L, 5, [&](int k, float z) { if (z < -180) return; for (int sd = -1; sd <= 1; sd += 2) { if (jr(k, sd, 15) < .4f) continue; float x = sd * (shore((float)sd, z - scroll) - 1 + jr(k, sd, 16) * 2.5f);   // little aqua ones along the waterline
            for (int q = 0; q < 3; q++) { float a = q * 2.1f + k; jCrystal(o, V(x + cosf(a) * .5f, SY - .3f, z + sinf(a) * .5f), V(cosf(a) * .5f, 1, sinf(a) * .5f), 1.2f + jr(k, q, 17) * 1.4f, .26f, V(.25f, .85f, .95f), (u32)(k * 3 + q)); } } });
        jEach(L, 120, [&](int k, float z) { float sd = (k & 1) ? 1.0f : -1.0f, x = sd * 21; if (z > 0) return;   // a thin waterfall dropping from the roof, lit teal
            for (int i = 0; i < 4; i++) beam(g, V(x + (i - 1.5f) * .9f, SY + 34, z), V(x + (i - 1.5f) * 1.1f, SY, z), 1.0f, V(.25f, .85f, .90f), .28f, cam);
            for (int i = 0; i < 16; i++) { float f = fmodf(time * .9f + jr(k, i, 18), 1.0f), y = SY + 34 * (1 - f * f), xx = x + (jr(k, i, 19) - .5f) * 3.6f; beam(g, V(xx, y, z + .3f), V(xx, tmax(SY, y - 3.5f), z + .3f), .16f, V(.75f, 1, 1), .5f, cam); }
            sprite(g, V(x, SY + .8f, z + .5f), 4.5f, G_SOFT, V(.35f, .85f, .9f), .3f); });
        jEach(L, 34, [&](int k, float z) { if (z > -14) return; float x = (jr(k, 0, 20) - .5f) * 44; beam(g, V(x, SY + 34, z), V(x + 6, SY, z + 4), 3.2f, k & 1 ? V(.35f, .45f, 1) : V(.65f, .35f, 1), .16f, cam, G_SHAFT); });
        for (int i = 0; i < 7; i++) { float x = -36 + i * 12 + 5 * sinf(time * .3f + i * 1.9f);   // the far end: curtains of teal and violet light
            beam(g, V(x * .8f, SY + 6, -175), V(x * .8f + 6 * sinf(time * .2f + i), SY + 36, -175), 8, i % 3 == 2 ? V(.45f, .30f, 1) : V(.12f, .85f, .72f), .24f + .08f * sinf(time * .8f + i * 2), cam); }
        sprite(g, V(0, SY + 14, -180), 34, G_SOFT, V(.12f, .75f, .74f), .36f);
        for (int i = 0; i < 340; i++) { float z = 4 - fmodf(jr(i, 0, 21) * 170 + 17000 - fmodf(scroll, 170), 170), x = (jr(i, 1, 21) - .5f) * 62 + sinf(time * .5f + i) * 1.2f, y = SY + .5f + jr(i, 2, 21) * 26 + sinf(time * .7f + i * .7f) * .8f;   // sparkles: twinkling, the brightest with a thin cross flare
            float tw = .5f + .5f * sinf(time * (1.2f + jr(i, 3, 21) * 2.4f) + i * 1.7f); tw *= tw * smooth(4, 14, cam.z - z) * smooth(140, 45, cam.z - z) * (.45f + .55f * smooth(6, 16, fabsf(x))); /* thinner far off and over the lane, so enemies stay readable */ if (tw < .06f) continue; vec3 p = V(x, y, z), c = i % 3 == 0 ? V(1, .62f, .95f) : i % 3 == 1 ? V(.90f, .92f, 1) : V(.55f, .85f, 1);
            float ds = 1 + tmax(0.0f, cam.z - z) * .018f;   // far ones a little bigger, so they don't vanish between pixels
            sprite(g, p, (.28f + .14f * tw) * ds, G_SOFT, c, tw); if (i % 3 == 0) { float s = (.8f + jr(i, 4, 21) * .9f) * tw * ds; beam(g, p - V(s, 0, 0), p + V(s, 0, 0), .09f * ds, c, tw * .9f, cam); beam(g, p - V(0, s, 0), p + V(0, s, 0), .09f * ds, c, tw * .9f, cam); } }
        break; }
    default: break;
    }
}
