// drawhaz.h - what the hazards look like: the rope bridges and how they come down, holes and cracks in lake ice, the railway with its
// tunnels, signals and trains. And rivals, who get drawn like anybody else and then turned over by whatever trick they're in.
// Included by draw.h, before drawWorld.
#pragma once

static void drawBridge(const Site& s, const vec3& eye, float time) {
    const vec3 Y = V(0, 1, 0), wood = V(0.46f, 0.33f, 0.22f), rope = V(0.66f, 0.55f, 0.38f), snow = V(0.95f, 0.97f, 1.0f), orange = V(1.0f, 0.46f, 0.05f); const float z0 = s.z - GORGEW - 3, z1 = s.z + GORGEW + 3; const bool gone = brGone(s.k), falling = g_brK == s.k;
    const vec3 d = norm(V(s.xb - s.xa, 0, z1 - z0)), S = V(d.z, 0, -d.x); const float dist = len(V(s.x, eye.y, s.z) - eye);
    auto at = [&](float z) { return V(deckX(s, z), deckY(s, z), z); };
    auto up = [&](float z) { return !gone && (!falling || z > g_brFront); };
    auto sway = [&](float z) { return falling && z > g_brFront ? 0.16f * sinf(time * 31 + z * 2) * expf(-(z - g_brFront) * 0.16f) : 0.0f; };
    for (int i = (int)ceilf(z0 / 0.8f); i * 0.8f <= z1; i++) {   // the planks: no two quite the same, some with snow still on
        const float z = i * 0.8f; if (!up(z)) continue; const float a = h01(i, 3, 881) - 0.5f, b = h01(i, 4, 881); const vec3 c = at(z) + Y * (sway(z) - 0.05f), D = norm(at(z + 0.4f) - at(z - 0.4f)), X = norm(S + d * (a * 0.06f)), N = norm(cross(D, X));
        obox(c + S * (a * 0.35f), X * (DECKW - 0.15f + 0.3f * b), N * 0.05f, D * 0.355f, wood * (0.80f + 0.45f * b), L_WOOD, 0.8f); if (b > 0.45f && dist < 130) obox(c + S * (a * 5) + N * 0.065f, X * (0.8f + 1.8f * h01(i, 5, 881)), N * 0.02f, D * 0.30f, snow, L_POWDER);
    }
    for (int q = -1; q <= 1; q += 2) {   // both sides: posts, a hand rope, a foot rope, and the hangers between them
        const vec3 o = S * (DECKW * q); vec3 A = at(z0) + o, B = at(z1) + o; for (int e = 0; e < 2; e++) { const vec3 p = e ? B : A; beam(p - Y * 1.6f, p + Y * 2.6f, 0.17f, wood * 0.8f, L_BARK); rbox(p + Y * 2.66f, S * 0.22f, Y * 0.10f, d * 0.22f, snow, L_POWDER); const vec3 g = p + d * (e ? 3.0f : -3.0f) + S * (0.5f * q); ribbon(p + Y * 2.4f, V(g.x, landH(g.x, g.z), g.z), tmax(0.035f, dist * 0.0024f), rope, eye);
            Shine sh(0.25f + 0.8f * g_lamps); obox(p + Y * 1.9f, S * 0.20f, Y * 0.16f, d * 0.20f, orange); obox(p + Y * 1.45f, S * 0.20f, Y * 0.10f, d * 0.20f, V(0.95f, 0.95f, 0.95f)); }
        const int N = 18; vec3 l = A + Y * 2.4f, k = A; for (int i = 1; i <= N; i++) { const float f = i / (float)N, z = lerpf(z0, z1, f); const vec3 foot = at(z) + o + Y * sway(z), hand = foot + Y * (2.4f - 1.25f * 4 * f * (1 - f)); if (up(z)) { const float w = tmax(0.04f, len(hand - eye) * 0.0024f); ribbon(l, hand, w, rope, eye); ribbon(k, foot, w, rope, eye); ribbon(hand, foot, w * 0.7f, rope * 0.85f, eye); } l = hand; k = foot; }
        if (gone || falling) for (int e = 0; e < 2; e++) { if (falling && e) continue; const vec3 p = (e ? B : A) + d * (e ? -2.6f : 2.6f); vec3 q0 = p + Y * 1.8f; for (int i = 1; i <= 5; i++) { const vec3 n = p - Y * (i * 1.9f) + S * (0.3f * sinf(time * 1.3f + i * 0.7f + e)); ribbon(q0, n, tmax(0.04f, dist * 0.0024f), rope, eye); q0 = n; } }   // what's left of the ropes
    }
    if (gone || falling) for (int e = 0; e < 2; e++) { if (falling && e) continue; const vec3 p = at(e ? z1 : z0) + d * (e ? -2.7f : 2.7f); for (int i = 0; i < 7; i++) { const float w = 0.10f * sinf(time * 1.3f + i * 0.5f + e); obox(p - Y * (0.9f + i * 0.85f) + S * w, S * (DECKW - 0.4f - 1.6f * h01(i, e, 883)) + Y * (h01(i, e, 884) - 0.5f), Y * 0.33f, d * 0.05f, wood * (0.75f + 0.3f * h01(i, e, 885)), L_WOOD, 0.8f); } }
    // poles that funnel you onto it
    { Shine sh(0.20f + 0.9f * g_lamps); for (int i = 1; i <= 4; i++) for (int q = -1; q <= 1; q += 2) { const float z = z0 - i * 9.0f, x = pathX(z) + q * (DECKW + 0.6f + i * 1.5f), y = landH(x, z), w = tmax(0.06f, len(V(x, y, z) - eye) * 0.0026f); beam(V(x, y - 0.3f, z), V(x, y + 2.3f, z), w, orange); beam(V(x, y + 1.3f, z), V(x, y + 1.7f, z), w * 1.15f, V(0.95f, 0.95f, 0.95f)); } }
}

static void iceDisc(float x, float z, float r, u32 id, const vec3& eye, bool rim) {   // open water: black-green, a paler ragged edge, a few floes
    const float y = groundH(x, z) + 0.05f; const int N = len(V(x, y, z) - eye) < 90 ? 14 : 9; auto R = [&](int i, float k) { const float a = (i % N) * 2 * PI / N, q = r * k * (0.82f + 0.34f * h01((int)id, i % N, 891)); return V(x + cosf(a) * q, y, z + sinf(a) * q); }; const vec3 up = V(0, 1, 0);
    for (int i = 0; i < N; i++) { if (rim) { const vec3 a = R(i, 1.22f) - up * 0.01f, b = R(i + 1, 1.22f) - up * 0.01f; faceTri(V(x, y - 0.01f, z), a, b, up, V(0.80f, 0.92f, 0.98f)); } faceTri(V(x, y + 0.015f, z), R(i, 1), R(i + 1, 1), up, V(0.025f, 0.085f, 0.115f)); }
    for (int i = 0; i < 4; i++) { const float a = h01((int)id, i, 892) * 6.28f, q = r * 0.55f * h01((int)id, i, 893); obox(V(x + cosf(a) * q, y + 0.03f, z + sinf(a) * q), V(cosf(a * 3), 0, sinf(a * 3)) * (0.22f + 0.12f * i), V(0, 0.05f, 0), V(-sinf(a * 3), 0, cosf(a * 3)) * 0.24f, V(0.74f, 0.88f, 0.95f)); }
}
static void iceCracks(float x, float z, float r, u32 id, float k, const vec3& eye) {   // jagged lines running out from a point, k 0..1 of the way
    const float y = groundH(x, z) + 0.045f; if (len(V(x, y, z) - eye) > 110) return; const vec3 up = V(0, 1, 0);
    for (int i = 0; i < 7; i++) { float a = (i + 0.6f * h01((int)id, i, 895)) * 2 * PI / 7; vec3 p = V(x, y, z); const float L = r * (0.9f + 1.3f * h01((int)id, i, 896)) * k / 4; for (int j = 0; j < 4; j++) { a += (h01((int)id, i * 8 + j, 897) - 0.5f) * 1.1f; const vec3 q = p + V(cosf(a), 0, sinf(a)) * L, s = V(-sinf(a), 0, cosf(a)) * tmax(0.05f * (1 - j * 0.18f), len(p - eye) * 0.0020f); faceTri(p - s, p + s, q, up, V(0.96f, 0.99f, 1.0f)); faceTri(p + s, q + s * 0.6f, q, up, V(0.10f, 0.22f, 0.30f)); p = q; } }
}
static void drawLake(const Site& s, const vec3& eye) {
    for (int i = 0; i < LHOLES; i++) { const Hole h = lakeHole(s, i); iceCracks(h.x, h.z, h.r * 1.9f, (u32)(s.k * 16 + i), 1, eye); iceDisc(h.x, h.z, h.r, (u32)(s.k * 16 + i), eye, true);
        Shine sh(0.20f + 0.9f * g_lamps); const vec3 p = V(h.x, groundH(h.x, h.z), h.z - h.r - 1.4f); const float w = tmax(0.05f, len(p - eye) * 0.0026f); beam(p - V(0, 0.2f, 0), p + V(0, 1.7f, 0), w, V(1.0f, 0.46f, 0.05f)); flatTri(p + V(0, 1.7f, 0), p + V(0, 1.15f, 0), p + V(0.75f, 1.42f, 0), V(1.0f, 0.20f, 0.10f)); }   // somebody has marked them
    for (int i = 0; i < 16; i++) { const float x = pathX(s.z) + (h01(s.k, i, 898) - 0.5f) * 46, z = s.z + (h01(s.k, i, 899) - 0.5f) * (2 * LAKEF - 16); if (iceAt(x, z)) iceCracks(x, z, 3.5f, (u32)(s.k * 64 + i + 7), 1, eye); }
}

// ---- the railway
static void trainBox(const Site& s, float x0, float x1, float y0, float y1, float hz, vec3 col, int layer, float z = 0, bool round = false) {   // a box along the track, cut off where the tunnels start
    x0 = tmax(x0, s.x - s.hw); x1 = tmin(x1, s.x + s.hw); if (x1 - x0 < 0.02f) return; const vec3 c = V((x0 + x1) * 0.5f, s.ya + (y0 + y1) * 0.5f, s.z + z), X = V((x1 - x0) * 0.5f, 0, 0), Yh = V(0, (y1 - y0) * 0.5f, 0), Z = V(0, 0, hz);
    if (round) rbox(c, X, Yh, Z, col, layer, 0.7f, 10, 0.12f); else obox(c, X, Yh, Z, col, layer, 0.7f);
}
static void drawTrain(const Site& s, float time) {
    static const vec3 VAN[5] = { { 0.50f, 0.20f, 0.14f }, { 0.24f, 0.34f, 0.26f }, { 0.55f, 0.42f, 0.20f }, { 0.28f, 0.32f, 0.42f }, { 0.44f, 0.30f, 0.22f } }; const vec3 dark_ = V(0.10f, 0.10f, 0.12f), snow = V(0.95f, 0.97f, 1.0f), iron = V(0.32f, 0.32f, 0.35f), cream = V(0.92f, 0.86f, 0.70f), red = V(0.70f, 0.10f, 0.09f); const float D = TRN.dir;
    for (int i = 0; i < TRN.n; i++) {
        const Car& c = TRN.car[i]; const float f = s.x + D * (TRN.x - c.off), b = f - D * c.len; if (tmin(f, b) > s.x + s.hw || tmax(f, b) < s.x - s.hw) continue;
        auto box = [&](float a, float e, float y0, float y1, float hz, vec3 col, int layer = L_FLAT, float z = 0, bool rnd_ = false) { const float p = b + D * a, q = b + D * e; trainBox(s, tmin(p, q), tmax(p, q), y0, y1, hz, col, layer, z, rnd_); };   // (metres from the back of the car)
        for (int w = 0; w < 4; w++) { const float a = w < 2 ? 1.2f + w * 1.5f : c.len - 2.7f + (w - 2) * 1.5f, x = b + D * a; if (fabsf(x - s.x) > s.hw - 0.5f) continue; for (int q = -1; q <= 1; q += 2) { const vec3 o = V(x, s.ya + 0.64f, s.z + 0.76f * q); Knot k[2] = { { o - V(0, 0, 0.09f), 0.44f, 0.44f }, { o + V(0, 0, 0.09f), 0.44f, 0.44f } }; limb(k, 2, V(1, 0, 0), iron, L_METAL, 1, 10); const float a2 = TRN.x / 0.44f * -D; beam(o + V(cosf(a2), sinf(a2), 0) * 0.34f + V(0, 0, 0.11f * q), o - V(cosf(a2), sinf(a2), 0) * 0.34f + V(0, 0, 0.11f * q), 0.045f, dark_); } }
        box(-1.1f, 0.05f, 0.75f, 0.95f, 0.12f, dark_);   // the coupling
        if (c.kind == 0) {   // the engine: a long nose, a cab, a plough and one big lamp
            box(0, c.len, 0.75f, 1.12f, 1.42f, dark_, L_METAL); box(0.2f, c.len - 4.6f, 1.12f, 3.25f, 1.32f, red, L_PAINT, 0, true); box(0.2f, c.len - 4.6f, 1.95f, 2.25f, 1.345f, cream, L_PAINT); box(c.len - 4.6f, c.len - 1.9f, 1.12f, 3.80f, 1.45f, red, L_PAINT, 0, true); box(c.len - 4.8f, c.len - 1.6f, 3.80f, 4.02f, 1.56f, snow, L_POWDER, 0, true); box(c.len - 1.9f, c.len - 0.2f, 1.12f, 2.55f, 1.30f, red, L_PAINT, 0, true); box(c.len - 1.9f, c.len - 0.18f, 1.95f, 2.25f, 1.325f, cream, L_PAINT);
            { const vec3 glass = mix(V(0.12f, 0.18f, 0.24f), V(1.5f, 1.1f, 0.5f), g_lamps * 0.8f); for (int q = -1; q <= 1; q += 2) box(c.len - 4.1f, c.len - 2.4f, 2.70f, 3.45f, 0.02f, glass, L_FLAT, 1.46f * q); box(c.len - 1.92f, c.len - 1.86f, 2.70f, 3.45f, 1.10f, glass); }
            for (int v = 0; v < 5; v++) for (int q = -1; q <= 1; q += 2) box(1.0f + v * 1.4f, 1.9f + v * 1.4f, 2.45f, 2.95f, 0.02f, dark_, L_METAL, 1.335f * q); box(3.4f, 4.4f, 3.25f, 3.75f, 0.32f, dark_, L_METAL); box(0.4f, c.len - 4.8f, 3.25f, 3.33f, 0.95f, snow, L_POWDER);
            for (int k = 0; k < 4; k++) box(c.len - 0.25f + k * 0.22f, c.len + k * 0.22f, 0.22f, 1.25f - k * 0.20f, 1.55f - k * 0.38f, V(0.95f, 0.72f, 0.08f), L_PAINT);
            const float lx = f + D * 0.05f; if (fabsf(lx - s.x) < s.hw) { const vec3 at = V(lx, s.ya + 2.30f, s.z); sphere(at, 0.24f, V(2.6f, 2.3f, 1.5f), 8); addLight(at + V(D * 6, 0.4f, 0), 26, V(1.5f, 1.25f, 0.8f) * ((0.25f + 0.75f * g_lamps) * T_LAMPX)); }
        } else if (c.kind == 1) {   // a goods van
            const vec3 v = VAN[(s.k + i * 3) % 5]; box(0, c.len, 0.75f, 1.08f, 1.35f, dark_, L_METAL); box(0.1f, c.len - 0.1f, 1.08f, 3.60f, 1.40f, v, L_LOG); box(0, c.len, 3.60f, 3.86f, 1.48f, snow, L_POWDER, 0, true); for (int q = -1; q <= 1; q += 2) { box(c.len * 0.5f - 1.2f, c.len * 0.5f + 1.2f, 1.15f, 3.40f, 0.04f, v * 0.72f, L_WOOD, 1.42f * q); for (int k = 0; k < 6; k++) box(0.12f + k * (c.len - 0.36f) / 5, 0.24f + k * (c.len - 0.36f) / 5, 1.08f, 3.60f, 0.04f, v * 0.55f, L_METAL, 1.42f * q); box(c.len * 0.5f - 1.3f, c.len * 0.5f + 1.3f, 3.38f, 3.46f, 0.05f, iron, L_METAL, 1.44f * q); }
        } else if (c.kind == 2) {   // a flat car: the low one, for hopping over
            box(0, c.len, 0.78f, 1.12f, 1.38f, V(0.30f, 0.24f, 0.18f), L_WOOD); box(0.2f, c.len - 0.2f, 1.12f, 1.22f, 1.25f, snow, L_POWDER); for (int k = 0; k < 6; k++) for (int q = -1; q <= 1; q += 2) box(0.5f + k * 2.0f, 0.62f + k * 2.0f, 0.9f, 1.42f, 0.05f, V(0.95f, 0.46f, 0.06f), L_FLAT, 1.38f * q);
        } else {   // a tank
            box(0, c.len, 0.75f, 1.05f, 1.30f, dark_, L_METAL); const float a = tmax(tmin(b, f) + 0.4f, s.x - s.hw), e = tmin(tmax(b, f) - 0.4f, s.x + s.hw); if (e - a > 0.3f) { const float y = s.ya + 2.28f; Knot k[4] = { { V(a, y, s.z), 0.9f, 0.9f }, { V(a + 0.14f, y, s.z), 1.22f, 1.22f }, { V(e - 0.14f, y, s.z), 1.22f, 1.22f }, { V(e, y, s.z), 0.9f, 0.9f } }; limb(k, 4, V(0, 0, 1), V(0.78f, 0.80f, 0.82f), L_METAL, 0.5f, 14); for (int j = 0; j < 2; j++) { const float x = j ? e : a; faceTri(V(x, y + 0.9f, s.z), V(x, y - 0.6f, s.z - 0.75f), V(x, y - 0.6f, s.z + 0.75f), V(j ? 1.0f : -1.0f, 0, 0), V(0.6f, 0.62f, 0.64f)); } }
            box(0.9f, c.len - 0.9f, 3.42f, 3.56f, 0.62f, snow, L_POWDER, 0, true); for (int q = 0; q < 3; q++) box(1.6f + q * 3.8f, 1.8f + q * 3.8f, 1.0f, 3.53f, 1.25f, iron, L_METAL); box(c.len * 0.5f - 0.35f, c.len * 0.5f + 0.35f, 3.4f, 3.75f, 0.35f, iron, L_METAL); box(0.6f, c.len - 0.6f, 2.15f, 2.45f, 1.235f, V(0.95f, 0.62f, 0.05f), L_PAINT);
        }
    }
    (void)time;
}
static void drawRail(const Site& s, const vec3& eye, float time) {
    const vec3 Y = V(0, 1, 0), steel = V(0.62f, 0.64f, 0.68f), rust = V(0.40f, 0.26f, 0.18f), stone = V(0.50f, 0.48f, 0.46f), snow = V(0.95f, 0.97f, 1.0f); const float x0 = s.x - s.hw, x1 = s.x + s.hw, dist = len(V(clampf(eye.x, x0, x1), s.ya, s.z) - eye);
    for (float x = x0; x < x1; x += 3) {   // ballast showing through the snow, following the ground
        const float a = x, b = tmin(x + 3, x1); auto g = [&](float px, float w) { const float z = s.z + w; return V(px, tmax(meshH(px, z), s.ya - 0.1f) + 0.05f, z); }; const vec3 c = V(0.42f, 0.40f, 0.40f) * (0.9f + 0.25f * h01((int)x, s.k, 887)); for (int q = -1; q <= 1; q += 2) { faceTri(g(a, 0), g(b, 0), g(b, 1.75f * q), Y, c); faceTri(g(a, 0), g(b, 1.75f * q), g(a, 1.75f * q), Y, c); } }
    if (dist < 130) for (float x = x0 + 0.4f; x < x1; x += 0.8f) obox(V(x, s.ya + 0.10f, s.z), V(0.13f, 0, 0), Y * 0.07f, V(0, 0, 1.25f), V(0.30f, 0.22f, 0.16f) * (0.8f + 0.4f * h01((int)(x * 8), s.k, 888)), L_WOOD);
    for (int q = -1; q <= 1; q += 2) { obox(V((x0 + x1) * 0.5f, s.ya + 0.22f, s.z + 0.74f * q), V(s.hw, 0, 0), Y * 0.06f, V(0, 0, 0.045f), rust, L_METAL); obox(V((x0 + x1) * 0.5f, s.ya + 0.285f, s.z + 0.74f * q), V(s.hw, 0, 0), Y * 0.008f, V(0, 0, tmax(0.045f, dist * 0.0012f)), steel, L_METAL); }
    for (int e = -1; e <= 1; e += 2) {   // a tunnel mouth at each end
        const vec3 X = V((float)e, 0, 0), Z = V(0, 0, 1), o = V(s.x + e * s.hw, s.ya, s.z); obox(o + X * 5 + Y * 1.6f + Z * 3.9f, X * 5, Y * 4.4f, Z * 1.7f, stone, L_ROCK, 0.4f); obox(o + X * 5 + Y * 1.6f - Z * 3.9f, X * 5, Y * 4.4f, Z * 1.7f, stone, L_ROCK, 0.4f); obox(o + X * 5 + Y * 5.6f, X * 5, Y * 0.95f, Z * 5.6f, stone * 0.92f, L_ROCK, 0.4f); rbox(o + X * 5 + Y * 6.8f, X * 5.3f, Y * 0.55f, Z * 5.9f, snow, L_POWDER, 0.5f);
        for (int k = 0; k < 9; k++) { const float a = PI * (k + 0.5f) / 9; obox(o - X * 0.10f + Y * (2.75f + 2.1f * sinf(a)) + Z * (2.15f * cosf(a)), X * 0.25f, V(0, sinf(a), cosf(a)) * 0.34f, V(0, cosf(a), -sinf(a)) * 0.34f, stone * (1.15f + 0.15f * (k & 1)), L_ROCK, 1); }   // the arch
        const vec3 a = o + X * 0.35f - Z * 2.3f - Y * 0.5f, b = o + X * 0.35f + Z * 2.3f - Y * 0.5f, c = b + Y * 5.4f, d = a + Y * 5.4f, blk = V(0.012f, 0.012f, 0.016f); flatTri(a, b, c, blk); flatTri(a, c, d, blk); }
    // the crossing: signals that flash when something's coming, seen from up the hill
    const bool on = TRN.k == s.k && TRN.x > -TRN.v * 8 && TRN.x - trainLen() < s.hw + 10; const bool fl = fmodf(time, 0.84f) < 0.42f;
    for (int r = 0; r < 2; r++) for (int q = -1; q <= 1; q += 2) { const float z = s.z - (r ? 62.0f : 4.2f), x = pathX(z) + q * (r ? 12.5f : 9.5f), y = groundH(x, z); const vec3 p = V(x, y, z); if (len(p - eye) > 210) continue; const float w = tmax(0.07f, len(p - eye) * 0.0026f);
        beam(p - Y * 0.4f, p + Y * 3.6f, w, V(0.90f, 0.90f, 0.90f)); beam(p + Y * 1.2f, p + Y * 1.9f, w * 1.1f, V(0.80f, 0.10f, 0.08f)); for (int k = -1; k <= 1; k += 2) { obox(p + Y * 3.5f, V(0.85f, 0.42f * k, 0), V(-0.05f * k, 0.10f, 0), V(0, 0, 0.03f), V(0.94f, 0.94f, 0.94f)); obox(p + Y * 3.5f - V(0, 0, 0.035f), V(0.30f, 0.148f * k, 0), V(-0.05f * k, 0.10f, 0), V(0, 0, 0.012f), V(0.85f, 0.12f, 0.08f)); }
        obox(p + Y * 2.45f, V(0.62f, 0, 0), Y * 0.24f, V(0, 0, 0.07f), V(0.08f, 0.08f, 0.09f)); for (int k = 0; k < 2; k++) { const bool lit = on && (fl == (k == 0)); const vec3 c = p + Y * 2.45f + V(k ? 0.36f : -0.36f, 0, -0.10f); if (lit) { sphere(c, tmax(0.19f, len(p - eye) * 0.0045f), V(2.8f, 0.20f, 0.10f), 7); addLight(c - V(0, 0, 0.6f), 9, V(1.7f, 0.16f, 0.08f) * ((0.35f + 0.65f * g_lamps) * T_LAMPX)); } else sphere(c, 0.17f, V(0.28f, 0.04f, 0.04f), 7); } }
    if (TRN.k == s.k) drawTrain(s, time);
}
static void drawHazards(const Cam& cam, float time) {
    const vec3 eye = cam.eye; for (int k = (int)floorf((eye.z - 170) / SSEG); k <= (int)floorf((eye.z + 330) / SSEG); k++) { const Site& s = siteOf(k); if (!s.kind || (HOLLOW ? s.cb <= eye.z - 170 || s.ca >= eye.z + 330 : s.z < eye.z - 170 || s.z > eye.z + 330)) continue; if (s.kind == H_BRIDGE) drawBridge(s, eye, time); else if (s.kind == H_LAKE) drawLake(s, eye); else if (s.kind == H_CAVE) drawCave(s, eye, time); else drawRail(s, eye, time); }
    drawIcicles();
    for (size_t i = 0; i < HOLES.size(); i++) { const Hole& h = HOLES[i]; const u32 id = (u32)(fabsf(h.x) * 31 + fabsf(h.z) * 17); if (h.t < 0) { iceCracks(h.x, h.z, h.r * 1.5f, id, 1, eye); iceDisc(h.x, h.z, h.r, id, eye, true); } else iceCracks(h.x, h.z, h.r * 1.4f, id, clampf(1.15f - h.t / tmax(0.1f, T_ICEFUSE * GM.icefuse), 0.15f, 1), eye); }
}

// a rival: the same body as everyone, turned over about the hips by the trick, and a long scarf that streams out behind
static void drawRival(const Enemy& e) {
    const size_t v0 = g_wv.size(); drawEnemy(e); const float c = cosf(e.heading), s = sinf(e.heading); const vec3 F = V(s, 0, c), R = V(c, 0, -s), Y = V(0, 1, 0);
    if (len(e.pos - g_deye) < 110) { const Body body(1); const float t = e.anim, wind = tmin(1.0f, len(e.vel) / 25); vec3 p = e.pos + Y * (1.42f - e.an.cr.x) - F * 0.10f; for (int i = 0; i < 6; i++) { const vec3 q = p - F * (0.17f * wind + 0.03f) - Y * (0.13f * (1 - wind) + 0.02f) + R * (0.055f * sinf(t * 13 - i * 1.1f)) + Y * (0.05f * sinf(t * 10 - i * 0.9f)), w = R * 0.02f + Y * 0.075f; const vec3 col = i & 1 ? V(0.94f, 0.94f, 0.95f) : RIVALD[e.who].hat; litTri(p - w, p + w, q + w, col, L_CLOTH, 3); litTri(p - w, q + w, q - w, col, L_CLOTH, 3); p = q; } }
    if (fabsf(e.flip) < 0.01f && fabsf(e.spin) < 0.01f) return; const vec3 o = e.pos + Y * (e.fallT > 0 ? 0.35f : 0.95f);
    auto turn = [&](vec3 v) { return rotAxis(rotAxis(v, Y, e.spin), R, -e.flip); };
    for (size_t i = v0; i < g_wv.size(); i++) { WV& v = g_wv[i]; const vec3 p = turn(V(v.x, v.y, v.z) - o) + o, n = turn(V(v.nx / 127.5f - 1, v.ny / 127.5f - 1, v.nz / 127.5f - 1)); v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (u8)clampf(n.x * 127 + 127.5f, 0, 255); v.ny = (u8)clampf(n.y * 127 + 127.5f, 0, 255); v.nz = (u8)clampf(n.z * 127 + 127.5f, 0, 255); }
}
