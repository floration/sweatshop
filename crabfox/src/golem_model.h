// golem_model.h - goochie: the MAGMA GOLEM, the volcano's boss: a heap of black rock risen out of the lava, a great diamond
// set in its chest, two hands floating loose in front of it. golem.h says how it fights.
#pragma once

static const vec3 GDIA = { 0, 12.5f, 8.8f }; static const float GDIA_R = 2.7f;   // the diamond, from the golem's foot
static const vec3 LAVA = { 1, .42f, .08f };

// a crack of lava running from a to b, jagged, thicker in the middle
static void gCrack(std::vector<Vtx>& g, vec3 a, vec3 b, float w, u32 seed, float al, vec3 cam) {
    vec3 p = a, d = b - a, s = norm(V(-d.y, d.x, 0)); for (int i = 1; i <= 5; i++) { float u = i / 5.0f; vec3 q = a + d * u + s * ((i < 5 ? hashf(seed, i, 61) - .5f : 0) * len(d) * .34f); beam(g, p, q, w * (1.1f - .7f * fabsf(u - .5f)), LAVA, al, cam); p = q; }
}
// a cut diamond facing you: a flat table, eight crown facets round it and the girdle, every facet its own brightness, glints wandering over them
static void gDiamond(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 c, float r, float t, float flash, float hurt, vec3 cam) {
    vec3 col = mix(V(.45f, .88f, 1), V(1, .45f, .75f), hurt); auto P = [&](float a, float rr, float z) { return c + V(cosf(a) * rr, sinf(a) * rr * 1.08f, z); };
    auto F3 = [&](vec3 a, vec3 b, vec3 d, float br) { vec3 k = mix(mix(col * br, WHITE3, clampf(br - .75f, 0, .8f)), WHITE3, flash > 0 ? .4f : 0); vec3 n = V(0, 0, 1); vtxN(o, a, n, k, M_EMIT); vtxN(o, b, n, k, M_EMIT); vtxN(o, d, n, k, M_EMIT); };
    for (int i = 0; i < 8; i++) { float a0 = i * PI / 4 + PI / 8, a1 = a0 + PI / 4, am = a0 + PI / 8; auto B = [&](int k) { return .38f + .42f * hashf(i, k, 7) + .45f * powf(.5f + .5f * sinf(t * 1.7f + i * 2.4f + k * 1.9f), 10); };
        vec3 g0 = P(a0, r, 0), g1 = P(a1, r, 0), gm = P(am, r * 1.0f, 0), t0 = P(a0, r * .56f, r * .42f), t1 = P(a1, r * .56f, r * .42f), k = P(am, r * .8f, r * .24f);
        F3(t0, t1, k, B(0)); F3(t0, g0, k, B(1)); F3(t1, g1, k, B(2)); F3(g0, gm, k, B(3)); F3(g1, gm, k, B(4));
        F3(c + V(0, 0, r * .42f), t0, t1, .62f + .25f * sinf(t * 2 + i * .8f)); }
    sprite(g, c + V(0, 0, 1), r * 2.1f, G_SOFT, col, .42f + .12f * sinf(t * 4)); for (int k = 0; k < 2; k++) { float a = t * .7f + k * 2.6f, s = powf(.5f + .5f * sinf(t * 2.3f + k * 2), 4); vec3 p = c + V(cosf(a) * r * .5f, sinf(a) * r * .5f, r * .6f); beam(g, p - V(2.2f * s, 0, 0), p + V(2.2f * s, 0, 0), .12f, WHITE3, s, cam); beam(g, p - V(0, 2.2f * s, 0), p + V(0, 2.2f * s, 0), .12f, WHITE3, s, cam); }
}
// a stone hand. x: +z out along the fingers, +y the back of the hand. inner: which way its thumb is (+1 or -1). curl: 0 flat .. 1 a fist
static void gHand(std::vector<Vtx>& o, std::vector<Vtx>& g, const Xf& x, float inner, float curl, float t, float flash, float heat, vec3 cam) {
    vec3 A = V(.215f, .165f, .16f), B = V(.14f, .11f, .115f), C = V(.33f, .24f, .22f), hot = mix(LAVA, V(1, .8f, .35f), .5f + .5f * sinf(t * 6)); int m = M_LIT; if (flash > 0) { A = B = C = V(1, .8f, .6f); m = M_EMIT; }
    iBox(o, x, V(0, 0, 0), V(1.62f, .46f, 1.72f), hot, M_EMIT);   // the lava inside shows between the stones
    for (int i = 0; i < 4; i++) iBox(o, xfRot(x, V(0, 0, 1), (i - 1.5f) * .05f), V(-1.53f + i * 1.02f, .14f, .62f), V(.42f, .66f, .92f), i & 1 ? A : B, i & 1 ? C : A, m);
    iBox(o, x, V(-.95f, .10f, -1.15f), V(.86f, .80f, .66f), B, A, m); iBox(o, x, V(1.0f, .06f, -1.15f), V(.84f, .72f, .66f), A, C, m); iBox(o, x, V(0, -.30f, -1.9f), V(1.15f, .55f, .5f), B, m);
    // the palm: a heel, the thumb's pad, a pad under the fingers, lava in the creases between them
    iBox(o, x, V(inner * 1.0f, -.42f, -.62f), V(.82f, .46f, .98f), A, m); iBox(o, x, V(-inner * .95f, -.40f, -.80f), V(.78f, .38f, .80f), B, m); iBox(o, x, V(0, -.38f, .98f), V(1.92f, .36f, .56f), A * .9f, m); iBox(o, x, V(-inner * .9f, -.36f, .24f), V(.85f, .28f, .12f), B, m);
    auto seg = [&](vec3 a, vec3 b, float w, vec3 c) { limb(o, x, a, b, w * .70f, w * .70f, hot, M_EMIT); vec3 d = (b - a) * .10f; vec3 pa = x(a + d), pb = x(b - d); Xf l = xfLook((pa + pb) * .5f, pb - pa); float s = len(x.X); iBox(o, l, V(0, 0, 0), V(w * s, w * s, len(pb - pa) * .5f), c, c * 1.15f, m); };
    for (int i = 0; i < 4; i++) { float c = curl, a1 = c * 1.42f + .06f, a2 = a1 + c * 1.55f + .08f, spread = (i - 1.5f) * .17f * (1 - c), l1 = i == 0 || i == 3 ? 1.35f : 1.6f, l2 = l1 * .85f; vec3 b = V(-1.53f + i * 1.02f, .1f, 1.75f); vec3 k = b + V(spread * l1, -sinf(a1) * l1, cosf(a1) * l1), e = k + V(spread * l2, -sinf(a2) * l2, cosf(a2) * l2);
        vec3 t2 = e + V(spread * .3f, -sinf(a2 + c * .3f) * .42f, cosf(a2 + c * .3f) * .42f); seg(b, k, .41f, i & 1 ? B : A); seg(k, e, .36f, i & 1 ? A : B); limb(o, x, e - (e - k) * .04f, t2, .27f, .25f, C, m); iBox(o, x, b + V(0, .30f, -.04f), V(.38f, .40f, .30f), C, C * 1.15f, m); }
    { vec3 b = V(inner * 1.85f, -.15f, -.6f), k0 = V(inner * 3.0f, -.1f, .55f), e0 = V(inner * 3.45f, -.05f, 1.95f), k1 = V(inner * 2.35f, -1.0f, .9f), e1 = V(inner * .75f, -1.55f, 1.95f); vec3 k = mix(k0, k1, curl), e = mix(e0, e1, curl); seg(b, k, .55f, A); seg(k, e, .48f, B); }
    float s = len(x.X); sprite(g, x.o, 3.4f * s, G_SOFT, LAVA, .16f + .5f * heat); if (heat > 0) for (int i = 0; i < 4; i++) sprite(g, x(V(-1.5f + i, 0, 2.0f)), 1.1f * s, G_SOFT, V(1, .55f, .15f), .7f * heat);
}
// a head of the golem's: the big one on its shoulders, and the little ones that break off it
static void gHead(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 c, float s, float mouth, float t, float flash, float mad, u32 seed, vec3 cam) {
    vec3 A = V(.20f, .155f, .15f), B = V(.13f, .10f, .105f), C = V(.33f, .24f, .22f); if (flash > 0) A = B = C = V(1, .85f, .7f); Xf x = xfAt(c, s); float fz = 1.0f, op = mouth;
    iRock(o, c + V(0, .15f, -.15f) * s, V(1.18f, 1.0f, 1.0f) * s, seed, A, C, .8f, 9, 6); iBox(o, x, V(0, -.05f, .25f), V(.92f, .62f, .68f), A, C); iBox(o, xfRot(x, V(1, 0, 0), .16f), V(0, .52f, .72f), V(1.05f, .20f, .34f), B, C);   // the skull, the brow
    iBox(o, x, V(0, -.62f - .42f * op, .32f), V(.86f, .26f, .72f), B, A); iBox(o, x, V(0, -.42f - .18f * op, .55f), V(.70f, .06f + .20f * op, .36f), V(1, .55f, .12f), M_EMIT);   // the jaw, the fire in its mouth
    for (int i = 0; i < 4; i++) iBox(o, x, V(-.54f + i * .36f, -.40f - .72f * op * (i & 1), .96f), V(.10f, .13f, .07f), C);
    for (int e = -1; e <= 1; e += 2) { Xf q = xfRot(xfMove(x, V(e * .44f, .20f, fz - .06f)), V(0, 0, 1), e * (.22f + .2f * mad)); iBox(o, q, V(0, 0, 0), V(.29f, .15f, .06f), mix(V(1, .75f, .25f), V(1, .95f, .8f), mad), M_EMIT); sprite(g, x(V(e * .44f, .20f, fz + .15f)), (.75f + .25f * mad) * s, G_SOFT, V(1, .5f - .2f * mad, .1f), .8f + .2f * sinf(t * 9 + e)); spike(o, x, V(e * .8f, .7f, -.1f), V(e * (1.45f), 1.55f, -.2f), .28f, 6, B); iRock(o, x(V(e * 1.1f, -.15f, .05f)), V(.32f, .5f, .45f) * s, seed + 5 + e, B, C, .5f, 6, 4); }
    iBox(o, x, V(0, -.08f, fz), V(.13f, .20f, .10f), B, C); sprite(g, x(V(0, -.45f, 1.1f)), (.6f + op) * s, G_SOFT, LAVA, .35f + .5f * op); gCrack(g, x(V(-.2f, .95f, 1.0f)), x(V(.25f, .3f, 1.08f)), .07f * s, seed, .8f, cam);
}
static void gBody(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 b, float t, float mouth, float flash, float diaFlash, float hpK, bool mad, vec3 cam) {
    vec3 A = V(.165f, .125f, .125f), B = V(.11f, .088f, .093f), C = V(.27f, .19f, .175f), W = V(1, .55f, .30f); auto K = [&](vec3 c) { return flash > 0 ? mix(c, W, .45f) : c; }; float br = sinf(t * 1.6f) * .25f; vec3 u = b + V(0, br, 0); auto R = [&](vec3 p, vec3 r, u32 s, vec3 c, int nu = 9, int nv = 6) { iRock(o, u + p, r, s, K(c), K(C), .7f, nu, nv); };
    R(V(0, 3.0f, -1), V(8.6f, 5.5f, 5.5f), 11, B); R(V(0, 12.8f, -1.2f), V(11.8f, 7.4f, 6.8f), 12, A, 11, 7); R(V(-5.6f, 8.0f, 2.5f), V(4.2f, 3.6f, 3.4f), 13, B); R(V(5.6f, 8.0f, 2.5f), V(4.2f, 3.6f, 3.4f), 14, B); R(V(0, 6.0f, 4.6f), V(4.6f, 2.8f, 2.6f), 15, A);
    for (int s = -1; s <= 1; s += 2) { R(V(s * 6.2f, 14.8f, 3.6f), V(4.4f, 4.0f, 3.6f), 20 + s, A); R(V(s * 12.8f, 17.0f, -1), V(5.4f, 4.6f, 5.0f), 23 + s, B); R(V(s * 15.6f, 13.4f, -.5f), V(2.6f, 3.0f, 2.8f), 26 + s, A, 7, 5); for (int k = 0; k < 3; k++) spike(o, JI, u + V(s * (11.0f + k * 2.2f), 20.0f - k * .7f, -1.0f), u + V(s * (12.2f + k * 3.0f), 25.0f - k * 1.6f, -2), 1.1f - k * .15f, 6, K(B)); }
    R(V(0, 20.0f, -1), V(4.4f, 3.0f, 3.8f), 31, B); gHead(o, g, u + V(sinf(t * .7f) * .5f, 24.0f, 1.5f), 3.7f, mouth, t, flash, mad ? 1.0f : 0.0f, 33, cam);
    for (int i = 0; i < 10; i++) { float a = i * 2 * PI / 10 + .2f; iRock(o, u + GDIA + V(cosf(a) * 3.65f, sinf(a) * 3.85f, -.8f), V(1.25f, 1.1f, 1.3f), 40 + i, K(i & 1 ? A : B), K(C), .6f, 6, 4); }   // the claws of rock that hold the stone
    gDiamond(o, g, u + GDIA, GDIA_R, t, diaFlash, mad ? .75f : 0, cam);
    float p = .75f + .25f * sinf(t * (mad ? 9 : 3)); vec3 z = u + V(0, 0, 7.6f);
    static const float CR[10][5] = { { -4, 10, -9, 5, .30f }, { 4, 10, 9, 5.5f, .30f }, { -3.5f, 16.5f, -8.5f, 19, .28f }, { 3.5f, 16.5f, 8.8f, 18.5f, .28f }, { 0, 8.5f, 1, 2, .34f }, { -8, 14, -12.5f, 15.5f, .24f }, { 8, 14, 12.8f, 15, .24f }, { -5, 4, -7.5f, 0, .26f }, { 5, 4, 7, -.5f, .26f }, { 0, 16.6f, .5f, 19.5f, .26f } };
    for (int i = 0; i < 10; i++) { const float* c = CR[i]; gCrack(g, z + V(c[0], c[1], 0), z + V(c[2], c[3], -1.5f), c[4] * (mad ? 1.5f : 1.0f) * (1 + (1 - hpK) * .6f), 50 + i, p, cam); }
    sprite(g, b + V(0, .5f, 6), 13, G_SOFT, LAVA, .55f); sprite(g, u + V(0, 10, 6), 14, G_SOFT, LAVA, mad ? .22f : .10f);
    for (int i = 0; i < 12; i++) { float f = fmodf(t * .7f + hashf(i, 1, 71), 1.0f), a = hashf(i, 2, 71) * PI; sprite(g, b + V(cosf(a) * (8 + f * 6), 3.5f * sinf(f * PI), 5 + sinf(a) * 3), 1.3f - f * .7f, G_SOFT, mix(V(1, .7f, .25f), LAVA, f), 1 - f); }   // lava slopping round its waist
}
// a pillar it has knocked over: a stack of drums from a to b
static void gPillar(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 a, vec3 b, float r, u32 seed, vec3 cam) {
    vec3 d = b - a; float L = len(d); int n = clampi((int)(L / 2.6f), 3, 14); d = d * (1 / L); for (int i = 0; i < n; i++) { vec3 p = a + d * (L * i / n), q = a + d * (L * (i + 1) / n - .14f); vec3 c = mix(V(.17f, .13f, .13f), V(.27f, .20f, .19f), hashf(seed, i, 5)); iTube(o, p, q, r, r, 8, c, M_LIT, true); iTube(o, q, q + d * .14f, r * .86f, r * .86f, 8, LAVA, M_EMIT, false); }
    vec3 z = V(0, 0, r); for (int k = 0; k < 3; k++) { float u = .12f + k * .3f; gCrack(g, a + d * (L * u) + z, a + d * (L * (u + .22f)) + z, .2f, seed + k, .9f, cam); }
}
