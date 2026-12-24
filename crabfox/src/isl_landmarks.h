// isl_landmarks.h - the world map's landmarks as you see them from the levels. k: 0 far off (a small hazy shape) .. 1 right there.
// They stand still at the end of the run, inside the fog's reach, and grow with k; the detail comes in as they do.
#pragma once

// ---- the desert's two pyramids: courses of worn blocks, a gold cap that glints, a doorway, vultures going round
static void lmPyramid(std::vector<Vtx>& o, vec3 b, float hw, float h, float yaw, float k, vec3 haze_, u32 seed) {
    auto sc = [&](vec3 c) { return mix(haze_, c, smooth(.05f, .55f, k)); }; const int N = 9 + (int)(k * 15); float ca = cosf(yaw), sa = sinf(yaw);
    auto C = [&](int q, float u) { float w = hw * (1 - u); float x = (q == 0 || q == 3 ? -w : w), z = (q < 2 ? w : -w); return b + V(x * ca + z * sa, h * u, -x * sa + z * ca); };
    for (int j = 0; j < N; j++) { float u0 = j / (float)N, u1 = (j + 1) / (float)N; bool gold = u0 > .87f;
        for (int q = 0; q < 4; q++) { vec3 n = V(0, .55f, 0) + V(q == 1 ? ca : q == 3 ? -ca : q == 0 ? sa : -sa, 0, q == 1 ? -sa : q == 3 ? sa : q == 0 ? ca : -ca); n = norm(n);
            const int M = tmax(1, (int)((1 - u0) * (2 + k * 9))); for (int i = 0; i < M; i++) { float f0 = i / (float)M, f1 = (i + 1) / (float)M; float s = .80f + .24f * hashf(j * 4 + q, i, seed); if (hashf(i, j + q * 40, seed + 3) < .06f * k) s *= .7f;
                vec3 c = gold ? V(1, .80f, .28f) : mix(V(.90f, .70f, .42f), V(.80f, .56f, .32f), (j & 1) * .6f) * s; float ub = u0 + (u1 - u0) * .82f;   // each course leans in, with a lit ledge on top
                vec3 A = mix(C(q, u0), C((q + 1) & 3, u0), f0), B = mix(C(q, u0), C((q + 1) & 3, u0), f1), D = mix(C(q, u0), C((q + 1) & 3, u0), f0) + V(0, h * (u1 - u0), 0), E = B + V(0, h * (u1 - u0), 0); D = mix(D, mix(C(q, u1), C((q + 1) & 3, u1), f0), .8f); E = mix(E, mix(C(q, u1), C((q + 1) & 3, u1), f1), .8f); (void)ub;
                iQ(o, A, B, E, D, n, sc(c)); } } }
}
static void lmDesert(FrameDesc& F, float k, float t, bool behind = false) {
    std::vector<Vtx>& o = F.dyn; vec3 hz = F.fogCol * .52f; float e = k * k * .6f + k * .4f, z = -238 + 36 * k, h = 34 + 66 * e; vec3 b = V(38 + 12 * k, SEA_Y - 1.5f, z);
    lmPyramid(o, b, h * .80f, h, .42f, k, hz, 11); lmPyramid(o, b + V(-h * 1.55f, 0, 14 * k - 4), h * .42f, h * .52f, .30f, k, hz, 23); if (k > .3f) lmPyramid(o, b + V(h * 1.35f, 0, -4), h * .30f, h * .38f, .5f, k, hz, 31);
    if (!behind) { float tw = powf(tmax(0.0f, sinf(t * .9f)), 6.0f); sprite(F.glow, b + V(0, h * .985f, 1), 3 + 5 * e, G_SOFT, V(1, .82f, .4f), (.25f + .5f * tw) * smooth(.1f, .5f, k)); }
    iFlock(o, b + V(-h * .1f, h * 1.12f, 6), 4 + (int)(k * 4), h * .55f + 6, .9f + 1.9f * e, t, mix(hz * .6f, V(.14f, .10f, .10f), k), 77);
}

// ---- the snow island's peak: a real mountain with shoulders and ridges, rock showing where it's too steep for snow
static void lmPeak(FrameDesc& F, float k, float t, bool night, float xo = 0) {
    float e = k * k * .6f + k * .4f, H = 38 + 84 * e, W = H * 1.55f; vec3 b = V(46 - 28 * k + xo, SEA_Y - 4 - 2 * k, -242 + 30 * k), hz = night ? F.fogCol * 1.25f : F.fogCol * V(.52f, .60f, .72f); int nx = 26 + (int)(k * 26), nz = 10 + (int)(k * 8);
    auto pk = [&](float x, float z, float px, float pz, float r, float s) { float dx = x - px, dz = z - pz, a = atan2f(dz, dx), d = sqrtf(dx * dx + dz * dz) / r; d *= 1 + .16f * sinf(a * 3 + s) + .09f * sinf(a * 7 + s * 2.3f); return d >= 1 ? 0.0f : powf(1 - d, 1.55f); };
    auto hf = [&](float X, float Z) { float x = X / H, z = Z / H; float m = pk(x, z, .02f, 0, 1.35f, 1), a = tmax(pk(x, z, -.52f, .12f, .85f, 4) * .74f, pk(x, z, -.98f, .02f, .55f, 6) * .46f), c = tmax(pk(x, z, .34f, .02f, .62f, 2) * .80f, pk(x, z, .82f, .05f, .70f, 5) * .54f), y = tmax(m, tmax(a, c)) + .12f * tmin(m, tmax(a, c));   /* a massif of several summits, never one cone */
        float rg = 1 - fabsf(2 * cnNoise(x * 5.5f + 9, z * 5.5f + 4) - 1), rg2 = 1 - fabsf(2 * cnNoise(x * 13 + 3, z * 13 + 8) - 1); return H * (y + (rg - .5f) * .19f * smooth(0, .35f, y) + (rg2 - .5f) * .05f * smooth(0, .25f, y)) - .06f * H * (1 - smooth(0, .1f, y)); };
    auto cf = [&](float x, float z, float y, float ny) { (void)x; (void)z; float sn = smooth(.34f, .60f, ny + .22f * (y / H) - .06f); vec3 c = mix(night ? V(.15f, .19f, .32f) : V(.24f, .30f, .42f), night ? V(.48f, .62f, .86f) : V(.78f, .87f, 1), sn); return mix(hz, c, smooth(.03f, .5f, k)); };
    iRange(F.dyn, b, W, W * .62f, nx, nz, hf, cf);
    float a = smooth(.25f, .6f, k); if (a > 0) for (int i = 0; i < 5; i++) { float f = fmodf(t * .05f + i * .2f, 1); beam(F.glow, b + V(H * (.02f + f * .2f), H * (1.0f - f * .02f), 3), b + V(H * (.32f + f * .55f), H * (1.04f + .05f * sinf(i * 3.0f)), 3), H * .035f * (1 + f), night ? V(.40f, .52f, .75f) : V(.95f, .97f, 1), .30f * a * (1 - f), F.cam, G_MIST); }   // snow blowing off the top
}

// ---- the city's stepped tower with its red beacon, the skyline round it filling in
static void lmCity(FrameDesc& F, float k, float t, bool night, float yOff = 0) {
    std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow; float e = k * k * .5f + k * .5f, S = 2.0f + 4.85f * e; vec3 b = V(-46 + 16 * k, SEA_Y - 2 + yOff, -236 + 34 * k), hz = F.fogCol * (night ? .55f : .52f); auto sc = [&](vec3 c) { return mix(hz, c, smooth(.05f, .5f, k)); };
    float lit = night ? 1.0f : smooth(.2f, .5f, k) * .6f;
    auto block = [&](vec3 p, float hw, float hd, float h, vec3 c, u32 s, int cols) { iBox(o, JI, p + V(0, h * .5f, 0), V(hw, h * .5f, hd), sc(c), sc(c * .8f)); if (lit <= 0) return;
        int rows = tmin(14, (int)(h / (hw * 2 / cols))); for (int r = 1; r < rows; r++) for (int i = 0; i < cols; i++) { if (hashf(i + 9, r, s) < .45f) continue; vec3 wc = (hashf(r, i, s + 1) < .8f ? V(1, .80f, .42f) : V(.55f, .80f, 1)) * (.55f * lit); float cw = hw / cols; vec3 q = p + V(-hw + cw * (2 * i + 1), h * r / rows, hd + .1f); iQ(o, q + V(-cw * .55f, -cw * .5f, 0), q + V(cw * .55f, -cw * .5f, 0), q + V(cw * .55f, cw * .5f, 0), q + V(-cw * .55f, cw * .5f, 0), V(0, 0, 1), mix(sc(c), wc, smooth(0, .3f, k + (night ? .3f : 0))), M_EMIT); } };
    static const vec3 BC[4] = { { .30f, .33f, .42f }, { .24f, .32f, .44f }, { .42f, .32f, .30f }, { .38f, .38f, .42f } };
    for (int i = 0; i < 22; i++) { float x = (i - 10.5f) * 3.6f + (hashf(i, 1, 9) - .5f) * 2; if (fabsf(x) < 4.5f) continue; float h = (3 + hashf(i, 2, 9) * 9) * (1.35f - fabsf(x) / 46), hw = 1.2f + hashf(i, 3, 9) * .9f; block(b + V(x * S, 0, (hashf(i, 4, 9) - .7f) * 6 * S * .5f), hw * S, hw * S * .6f, h * S, BC[i % 4], i * 7 + 1, 3); if (i % 3 == 0) iTube(o, b + V(x * S, h * S, -1), b + V(x * S, (h + 2.2f) * S, -1), .08f * S, .04f * S, 3, sc(V(.4f, .4f, .45f))); }
    float y = 0; static const float HW[5] = { 3.9f, 3.2f, 2.5f, 1.8f, 1.0f }, HH[5] = { 4, 7, 6, 4.5f, 2.5f }; vec3 glass = V(.34f, .50f, .68f);
    for (int j = 0; j < 5; j++) { block(b + V(0, y * S, 0), HW[j] * S, HW[j] * S * .8f, HH[j] * S, j & 1 ? glass * .85f : glass, 501 + j, 5); y += HH[j]; iBox(o, b + V(0, y * S, 0), V(HW[j] * 1.06f, .16f, HW[j] * .86f) * S, sc(V(.80f, .82f, .88f))); }
    iTube(o, b + V(0, y * S, 0), b + V(0, (y + 5) * S, 0), .28f * S, .06f * S, 6, sc(V(.80f, .82f, .88f))); float bl = sinf(t * 4) > .2f ? 1.0f : .15f; sprite(g, b + V(0, (y + 5.2f) * S, 1), (1.2f + .5f * bl) * S * .9f + 1.2f, G_SOFT, V(1, .18f, .12f), .35f + .55f * bl);
}

// ---- the cloud castle: round towers with violet roofs on a bed of cloud, gold trim, lit windows, bridges between the towers
static void lmCastle(FrameDesc& F, float k, float t, vec3 wall, vec3 roof, vec3 puffT, vec3 puffB, bool lit) {
    std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow; float e = k * k * .55f + k * .45f, S = 2.1f + 3.8f * e; vec3 b = V(48 - 28 * k, SEA_Y + 9 + 1 * k + .5f * sinf(t * .4f), -238 + 36 * k), hz = F.fogCol * V(.66f, .62f, .78f); auto sc = [&](vec3 c) { return mix(hz, c, smooth(.05f, .5f, k)); }; int n = 8 + (int)(k * 4);
    const vec3 gold = V(1, .78f, .30f);
    auto tower = [&](vec3 p, float r, float h, float rh, int s) { iTube(o, p, p + V(0, h, 0) * S, r * S, r * .92f * S, n, sc(wall * (.94f + .08f * (s % 2))), M_LIT, false); iTube(o, p + V(0, h - .5f, 0) * S, p + V(0, h + .1f, 0) * S, r * 1.18f * S, r * 1.18f * S, n, sc(wall * .86f)); iTube(o, p + V(0, h, 0) * S, p + V(0, h + rh, 0) * S, r * 1.34f * S, 0, n, sc(roof * (.88f + .1f * (s % 3))), M_LIT, false);
        iTube(o, p + V(0, h + rh - .2f, 0) * S, p + V(0, h + rh + 1.1f, 0) * S, .07f * S, .05f * S, 3, sc(gold)); float w = sinf(t * 3 + s) * .3f; tri(o, p + V(0, h + rh + 1.1f, 0) * S, p + V(1.5f, h + rh + .8f + w, 0) * S, p + V(0, h + rh + .4f, 0) * S, sc(s & 1 ? gold : V(.95f, .35f, .45f)), M_LIT);
        if (k > .15f) for (int i = 0; i < 3; i++) { vec3 q = p + V((i % 2 ? .3f : -.3f) * r, h * (.35f + i * .2f), r * 1.0f) * S; iQ(o, q + V(-.16f, -.4f, 0) * S, q + V(.16f, -.4f, 0) * S, q + V(.16f, .4f, 0) * S, q + V(-.16f, .4f, 0) * S, V(0, 0, 1), sc(lit ? V(1, .70f, .30f) : V(.36f, .34f, .58f)), lit ? M_EMIT : M_LIT); } };
    tower(b + V(0, 0, -1.5f) * S, 3.0f, 11, 6, 0); tower(b + V(-1.9f, 0, 1.6f) * S, 1.2f, 14, 4.2f, 1); tower(b + V(5.2f, 0, 0) * S, 1.5f, 8.5f, 4, 2); tower(b + V(-5.6f, 0, .4f) * S, 1.6f, 7.4f, 3.8f, 3); tower(b + V(9.2f, 0, -1) * S, 1.1f, 6, 3, 4); tower(b + V(-9.6f, 0, -1) * S, 1.2f, 9.5f, 3.4f, 5);
    iBox(o, b + V(0, 2.2f, 1.2f) * S, V(9.4f, 2.2f, .5f) * S, sc(wall * .92f)); for (int i = 0; i < 15; i++) iBox(o, b + V(-9 + i * 1.29f, 4.7f, 1.2f) * S, V(.36f, .4f, .5f) * S, sc(wall));   // the front wall and its teeth
    iBox(o, b + V(0, 1.7f, 1.8f) * S, V(1.2f, 1.7f, .2f) * S, sc(gold * .85f)); iBox(o, b + V(0, 1.5f, 2.02f) * S, V(.85f, 1.4f, .04f) * S, sc(V(.30f, .18f, .30f)));
    if (lit && k > .4f) sprite(g, b + V(0, 2, 2.4f) * S, 3.2f * S, G_SOFT, V(1, .62f, .25f), .35f);
    for (int i = 0; i < 15; i++) { float x = -13.5f + i * 1.93f; iPuff(o, b + V(x, -1.6f - (i % 3) * .9f - fabsf(x) * -.03f, 2.2f - (i % 2) * 1.6f) * S, (2.1f + (i * 37 % 5) * .25f) * S, sc(puffT), sc(puffB), i * 13 + 3, 3); }
}
// the rainbow that stands behind the castle on the map
static void lmRainbow(std::vector<Vtx>& g, vec3 c, float R, float w, float al, vec3 cam) {
    static const vec3 RB[6] = { { 1, .22f, .22f }, { 1, .56f, .18f }, { 1, .92f, .30f }, { .30f, .86f, .38f }, { .28f, .58f, 1 }, { .62f, .34f, .95f } }; const int N = 26;
    for (int i = 0; i < 6; i++) { float r = R - i * w; for (int s = 0; s < N; s++) { float a0 = PI * s / N, a1 = PI * (s + 1) / N; vec3 p0 = c + V(cosf(a0), sinf(a0), 0) * r, p1 = c + V(cosf(a1), sinf(a1), 0) * r, q0 = c + V(cosf(a0), sinf(a0), 0) * (r - w), q1 = c + V(cosf(a1), sinf(a1), 0) * (r - w); float f0 = al * smooth(0, .35f, sinf(a0)), f1 = al * smooth(0, .35f, sinf(a1)); (void)cam;
        gv(g, p0, .5f, 0, G_MIST + 1, RB[i], f0); gv(g, p1, .5f, 0, G_MIST + 1, RB[i], f1); gv(g, q1, .5f, 0, G_MIST + 1, RB[i], f1); gv(g, p0, .5f, 0, G_MIST + 1, RB[i], f0); gv(g, q1, .5f, 0, G_MIST + 1, RB[i], f1); gv(g, q0, .5f, 0, G_MIST + 1, RB[i], f0); } }
}

// ---- space: the ringed planet hanging in the sky, and the red-nosed rocket
static void lmPlanet(FrameDesc& F, vec3 c, float R, float t) {
    std::vector<Vtx>& o = F.dyn; const int NU = 34, NV = 22; vec3 ax = norm(V(.30f, 1, .28f)), U = norm(cross(ax, V(0, 0, 1))), W = cross(ax, U); vec3 sun = norm(V(-.55f, .55f, .62f));
    static vec3 P[2][NU + 1], C[2][NU + 1];
    for (int j = 0; j <= NV; j++) { float th = PI * j / NV; for (int i = 0; i <= NU; i++) { float ph = 2 * PI * i / NU; vec3 n = (U * cosf(ph) + W * sinf(ph)) * sinf(th) + ax * cosf(th); float v = j / (float)NV * 9 + (cnNoise(ph * 2 + t * .02f, j * .7f) - .5f) * 1.4f, bd = cnNoise(3.3f, v); vec3 col = mix(mix(V(.98f, .74f, .46f), V(.80f, .40f, .24f), smooth(.25f, .6f, bd)), V(1, .90f, .72f), smooth(.62f, .85f, bd));
            float dl = smooth(-.25f, .75f, dot(n, sun)); P[j & 1][i] = c + n * R; C[j & 1][i] = col * (.05f + .60f * dl); }
        if (j) for (int i = 0; i < NU; i++) { int a = (j - 1) & 1, b = j & 1; vec3 n = V(0, 0, 1); vtxN(o, P[a][i], n, C[a][i], M_EMIT); vtxN(o, P[a][i + 1], n, C[a][i + 1], M_EMIT); vtxN(o, P[b][i + 1], n, C[b][i + 1], M_EMIT); vtxN(o, P[a][i], n, C[a][i], M_EMIT); vtxN(o, P[b][i + 1], n, C[b][i + 1], M_EMIT); vtxN(o, P[b][i], n, C[b][i], M_EMIT); } }
    const int NR = 60; static const float RR[7] = { 1.30f, 1.46f, 1.62f, 1.70f, 1.76f, 1.95f, 2.12f }; static const vec3 RC[6] = { { .40f, .32f, .26f }, { .62f, .52f, .40f }, { .52f, .42f, .32f }, { .06f, .05f, .05f }, { .56f, .47f, .38f }, { .34f, .28f, .26f } };
    for (int r = 0; r < 6; r++) { if (r == 3) continue; for (int i = 0; i < NR; i++) { float a0 = 2 * PI * i / NR, a1 = 2 * PI * (i + 1) / NR; vec3 d0 = U * cosf(a0) + W * sinf(a0), d1 = U * cosf(a1) + W * sinf(a1); vec3 md = (d0 + d1) * .5f; float back = dot(md, sun * -1.0f), off = len(md - sun * dot(md, sun)); float sh = back > 0 && off * RR[r] < 1 ? .15f : 1.0f;   // the planet's shadow across them
        iQ(o, c + d0 * (R * RR[r]), c + d1 * (R * RR[r]), c + d1 * (R * RR[r + 1]), c + d0 * (R * RR[r + 1]), V(0, 0, 1), RC[r] * (sh * (.94f + .1f * hashf(i, r, 3))), M_EMIT); } }
}
static void lmRocket(FrameDesc& F, vec3 b, float S, vec3 up, float t, bool flying, bool pad) {
    std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow; const vec3 wh = V(.92f, .92f, .95f), red = V(.92f, .22f, .16f), dk = V(.24f, .25f, .30f); up = norm(up); vec3 X = norm(cross(up, V(0, 0, 1))), Z = cross(X, up); auto P = [&](float x, float y, float z) { return b + (X * x + up * y + Z * z) * S; };
    iTube(o, P(0, 1.6f, 0), P(0, 9.4f, 0), 1.35f * S, 1.25f * S, 12, wh, M_LIT, false); iTube(o, P(0, 9.4f, 0), P(0, 11.2f, 0), 1.25f * S, .85f * S, 12, red, M_LIT, false); iTube(o, P(0, 11.2f, 0), P(0, 13.4f, 0), .85f * S, 0, 12, red); iTube(o, P(0, 5.6f, 0), P(0, 6.2f, 0), 1.36f * S, 1.36f * S, 12, red, M_LIT, false); iTube(o, P(0, 2.4f, 0), P(0, 2.8f, 0), 1.4f * S, 1.4f * S, 12, dk, M_LIT, false);
    ellip(o, xfAt(P(0, 8, 1.15f), S), V(0, 0, 0), V(.5f, .5f, .25f), 8, 5, V(.35f, .75f, 1), V(.2f, .5f, .8f));
    for (int i = 0; i < 4; i++) { float a = i * PI / 2 + PI / 4, c = cosf(a), s = sinf(a); vec3 p0 = P(c * 1.2f, 4.4f, s * 1.2f), p1 = P(c * 2.9f, .2f, s * 2.9f), p2 = P(c * 1.2f, 1.6f, s * 1.2f); tri(o, p0, p1, p2, red, M_LIT); iTube(o, P(c * 1.2f, 3, s * 1.2f), p1, .16f * S, .1f * S, 4, red); }
    iTube(o, P(0, 1.6f, 0), P(0, .6f, 0), .6f * S, 1.0f * S, 10, dk);
    if (flying) { for (int i = 0; i < 7; i++) sprite(g, P(sinf(t * 31 + i) * .12f, .2f - i * 1.3f, 0), (1.9f - i * .18f) * S, G_SOFT, mix(V(1, .85f, .5f), V(1, .32f, .08f), i / 6.0f), .7f - i * .08f); }
    else sprite(g, P(0, .5f, 1), 1.8f * S * (.85f + .15f * sinf(t * 23)), G_SOFT, V(1, .6f, .2f), .45f);
    if (pad) { iBox(o, b + V(0, -.1f, 0) * S, V(6, .5f, 5) * S, V(.42f, .42f, .47f)); for (int e = 0; e < 2; e++) for (int j = 0; j < 6; j++) { float y = j * 2.2f; iBox(o, b + V(-3.6f + e * .0f, y + 1.1f, e * 1.4f - .7f) * S, V(.13f, 1.1f, .13f) * S, V(.62f, .20f, .16f)); if (e) { iTube(o, b + V(-3.6f, y, -.7f) * S, b + V(-3.6f, y + 2.2f, .7f) * S, .07f * S, .07f * S, 3, V(.62f, .20f, .16f)); iBox(o, b + V(-2.6f, y + 1.9f, 0) * S, V(1.1f, .08f, .3f) * S, V(.50f, .50f, .55f)); } }
        for (int i = 0; i < 6; i++) sprite(g, b + V(-5 + i * 2, .6f, 5.1f) * S, .55f * S + .3f, G_SOFT, (i + (int)(t * 4)) % 2 ? V(1, .3f, .2f) : V(1, .85f, .4f), .8f);
        for (int i = 0; i < 7; i++) { float f = fmodf(t * .22f + i / 7.0f, 1); beam(g, b + V(1 + f * 5, 1 + f * 1.8f, 3) * S, b + V(4 + f * 8, 1.4f + f * 2.4f, 3) * S, (.5f + f * 1.3f) * S, V(.80f, .80f, .86f), .4f * (1 - f), F.cam, G_MIST); } }
}
