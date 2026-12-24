// drawevents.h - what the events look like: the wall of snow behind you, trees alight and what's left of them, flames on the run,
// meteors and the rings where they'll land, boulders rolling across, wrecks. Included by draw.h, before drawWorld.
#pragma once

// one tongue of fire: a kite, facing you, wider at the bottom, that licks upwards
static void flame(vec3 p, float w, float h, float t, const Cam& cam, float heat) {
    const float a = 0.72f + 0.28f * sinf(t * 11 + p.x * 3 + p.z), s = sinf(t * 7 + p.z * 2) * 0.45f * w, dist = len(cam.eye - p); const vec3 R = norm(flatv(cam.r)), n = (cam.eye - p) * (0.05f / tmax(1.0f, dist)), red = V(1.25f, 0.20f, 0.03f) * heat, org = V(1.55f, 0.42f, 0.05f) * heat, yel = V(1.9f, 1.05f, 0.24f) * heat;
    if (dist > 70) { const vec3 tip = p + V(0, h * a, 0) + R * s, l = p - R * w + V(0, h * 0.2f, 0), r = p + R * w + V(0, h * 0.2f, 0); flatTri(l, r, tip, org); flatTri(l, p, r, yel); return; }
    // close to: a body that bends as it goes up, a second tongue forking off it, and a yellow heart
    auto tongue = [&](vec3 o, float w, float h, float bend, const vec3& lo, const vec3& hi) {
        const vec3 c1 = o + V(0, h * 0.24f, 0) + R * (bend * 0.25f), c2 = o + V(0, h * 0.58f, 0) + R * (bend * -0.35f), c3 = o + V(0, h, 0) + R * bend; const vec3 a0 = o - R * (w * 0.62f), b0 = o + R * (w * 0.62f), a1 = c1 - R * w, b1 = c1 + R * w, a2 = c2 - R * (w * 0.52f), b2 = c2 + R * (w * 0.52f);
        flatTri(a0, b0, b1, lo); flatTri(a0, b1, a1, lo); flatTri(a1, b1, b2, lo); flatTri(a1, b2, a2, lo); flatTri(a2, b2, c3, hi); };
    tongue(p, w * 0.62f, h * a, s, org, red); const float b = 0.5f + 0.5f * sinf(t * 9 + p.x * 5), c = 0.5f + 0.5f * sinf(t * 13 + p.z * 5); tongue(p + R * (w * 0.60f) - n * 0.5f, w * 0.42f, h * (0.40f + 0.35f * b), w * 0.35f, org, red); tongue(p - R * (w * 0.62f) - n * 0.3f, w * 0.40f, h * (0.34f + 0.38f * c), w * -0.35f, org, red); tongue(p + n, w * 0.26f, h * a * 0.52f, s * 0.5f, yel, org);
}
// a puff of smoke: a lump of it, not a square
// a puff of smoke, steam or powder: a card facing you that world.frag (kind 7, layer PUFF) turns into a ragged cloud. uv is -1..1 round 4 x its number
static void puff(vec3 p, float r, vec3 col, const Cam& cam, int seed = 0, float dens = 1) {
    const float d = len(p - cam.eye); if (r < 0.05f || d < 1.5f) return; const float n = 4.0f * (1 + (seed & 63)), a = clampf(dens, 0, 1) * clampf((d - 1.5f) / (r + 2), 0, 1); r *= 1.45f; const vec3 R = cam.r * r, U = cam.u * r, up = V(0, 1, 0);
    quadv(mkv(p - R - U, n - 1, -1, L_PUFF, col, a, up, K_LAVA), mkv(p + R - U, n + 1, -1, L_PUFF, col, a, up, K_LAVA), mkv(p + R + U, n + 1, 1, L_PUFF, col, a, up, K_LAVA), mkv(p - R + U, n - 1, 1, L_PUFF, col, a, up, K_LAVA));
}
static int g_fireLights = 0;
static void treeFlames(const Tree& t, float dist, float time, const Cam& cam) {
    const int n = dist < 45 ? 15 : dist < 110 ? 7 : 3; u32 s = t.id | 1u; const float big = dist < 45 ? 0.8f : dist < 110 ? 1.05f : 1.5f;
    for (int i = 0; i < n; i++) { const float f = (i + 0.4f) / n, y = t.h * (0.08f + 0.82f * f), r = t.kind == 1 ? t.r * 0.8f : t.h * 0.20f * (1 - f), a = i * 2.4f + rnd01(s), sz = 0.6f + 0.8f * rnd01(s); flame(V(t.x + cosf(a) * r, t.y + y, t.z + sinf(a) * r), t.h * (0.075f - 0.030f * f) * big * sz, t.h * (0.30f - 0.06f * f) * big * (0.5f + 0.5f * sz), time + rnd01(s) * 9, cam, 1); }
    if (dist < 75 && (t.id & 1) && g_fireLights < 14) { g_fireLights++; addLight(V(t.x, t.y + 2.5f, t.z), 17, V(1.3f, 0.58f, 0.16f) * ((0.85f + 0.15f * sinf(time * 13 + t.x)) * (0.35f + 0.65f * g_lamps) * T_LAMPX)); }
}
static void snowRing(vec3 at, float r0, float r1, vec3 col) {
    for (int i = 0; i < 24; i++) { const float a0 = i * 2 * PI / 24, a1 = (i + 1) * 2 * PI / 24; vec3 p[4] = { V(at.x + cosf(a0) * r0, 0, at.z + sinf(a0) * r0), V(at.x + cosf(a0) * r1, 0, at.z + sinf(a0) * r1), V(at.x + cosf(a1) * r1, 0, at.z + sinf(a1) * r1), V(at.x + cosf(a1) * r0, 0, at.z + sinf(a1) * r0) };
        for (auto& q : p) q.y = meshH(q.x, q.z) + 0.10f; flatTri(p[0], p[1], p[2], col); flatTri(p[0], p[2], p[3], col); }
}
static void drawEvents(const Cam& cam, float time) {
    const vec3 eye = cam.eye, snow = V(0.95f, 0.97f, 1.0f); const float lit = (0.35f + 0.65f * g_lamps) * T_LAMPX;
    if (HV.kind == EV_AVAL && fabsf(HV.z - eye.z) < 260) {   // rolling lumps, a row taller than the one in front, and a cloud standing over them
        for (int r = 0; r < 4; r++) for (int i = -9; i <= 9; i++) { const float z0 = HV.z - r * 6.0f, ph = i * 1.7f + r * 2.3f, roll = time * (2.6f - r * 0.3f) + ph, z = z0 + 2.2f * sinf(roll), x = pathX(z) + i * 6.0f + 2.0f * sinf(ph * 5), rad = 2.8f + r * 1.5f + 0.9f * sinf(ph * 3 + time), y = groundH(x, z) + 0.6f + r * 2.6f + 1.6f * fabsf(cosf(roll)); const float s = 0.84f + 0.05f * r; ball(V(x, y, z), rad, V(s, s * 1.02f, s * 1.06f), L_POWDER, 0.35f, r < 2 ? 9 : 8); }
        for (int i = 0; i < 70; i++) { const float u = time * (0.9f + 0.4f * h01(i, 1, 951)) + h01(i, 2, 951) * 9, f = u - floorf(u), x = pathX(HV.z) + (h01(i, (int)floorf(u), 952) - 0.5f) * 96, z = HV.z - 2 + f * 9; ball(V(x, groundH(x, z) + 0.5f + 7 * f * (1 - f) + 3 * h01(i, 3, 951), z), 0.35f + 0.7f * h01(i, 4, 951), snow, L_POWDER, 1, 5); }
        for (int i = 0; i < 60; i++) { const float u = time * 0.5f + h01(i, 5, 951) * 7, f = u - floorf(u), x = pathX(HV.z) + (h01(i, (int)floorf(u), 953) - 0.5f) * 110, z = HV.z - 16 - 14 * f; puff(V(x, groundH(x, z) + 9 + 13 * f, z), (2.0f + 3.0f * f) * (1 - f * f), V(0.86f, 0.89f, 0.95f), cam, i); }
    }
    if (HV.kind == EV_FIRE) {
        for (int k = 0; k < 200; k++) { Patch q; if (!firePatch(k, q)) break; const float d = len(q.p - eye); if (d > 170 || q.p.z < eye.z - 40) continue; const vec3 n = groundN(q.p.x, q.p.z); vec3 last;
            for (int i = 0; i <= 10; i++) { const float a = i * PI / 5, rr = q.r * (1.05f + 0.22f * sinf(a * 3 + k)); vec3 p = V(q.p.x + cosf(a) * rr, 0, q.p.z + sinf(a) * rr); p.y = meshH(p.x, p.z) + 0.05f; if (i) faceTri(V(q.p.x, meshH(q.p.x, q.p.z) + 0.05f, q.p.z), last, p, n, V(0.13f, 0.11f, 0.10f)); last = p; }
            const int m = d < 50 ? 12 : 7; for (int i = 0; i < m; i++) { const float a = i * 2.4f + k, rr = q.r * sqrtf((i + 0.3f) / m) * 0.9f; vec3 p = V(q.p.x + cosf(a) * rr, 0, q.p.z + sinf(a) * rr); p.y = meshH(p.x, p.z); flame(p, 0.34f + 0.12f * (i % 3), 1.0f + 0.35f * (i % 4), time + i, cam, 1); }
            if (d < 90) addLight(q.p + V(0, 1.2f, 0), 12, V(1.4f, 0.62f, 0.17f) * ((0.85f + 0.15f * sinf(time * 15 + k)) * lit)); }
        // (the smoke is in the air itself: g_smokeK thickens and browns the haze)
    }
    for (auto& m : METEORS) {
        const float k = clampf(m.t / m.T, 0, 1); const vec3 p = mix(m.from, m.to, k), d = norm(m.to - m.from); const float R = (5.5f + m.r * 1.5f) * 0.85f;
        { Shine sh(1.2f); for (int i = 0; i < 6; i++) { const float w = m.r * (1.0f - i * 0.15f); ribbon(p - d * (i * 5.0f), p - d * ((i + 1) * 5.0f + 1), w * 0.8f, mix(V(2.2f, 1.5f, 0.6f), V(0.9f, 0.16f, 0.05f), i / 5.0f), eye, 0.3f); } sphere(p, m.r, V(2.6f, 1.8f, 0.8f), 8); }
        for (int i = 0; i < 10; i++) { const float u = time * 1.3f + i * 0.1f, f = u - floorf(u); puff(p - d * (6 + 34 * f) + V(sinf(i * 9.0f), cosf(i * 7.0f), 0) * (1.6f * f), m.r * (0.5f + 0.9f * f) * (1 - f * 0.6f), V(0.24f, 0.21f, 0.20f), cam, i, 1.4f - 1.3f * f); }
        { const float pulse = fmodf(m.t * (2 + 6 * k), 1.0f); Shine sh(0.8f + 0.6f * k); const vec3 c = mix(V(1.0f, 0.12f, 0.06f), V(1.0f, 0.75f, 0.3f), pulse < 0.5f ? 0.0f : 0.5f); snowRing(m.to, R - 0.35f, R, c); snowRing(m.to, R * (1 - k) * 0.95f, R * (1 - k) * 0.95f + 0.28f, c); }
        addLight(p, 40, V(1.6f, 0.9f, 0.35f) * lit); addLight(m.to + V(0, 1, 0), 9 + 6 * k, V(1.2f, 0.25f, 0.08f) * (k * lit)); }
    if (HV.kind == EV_METEOR) for (int i = 0; i < 7; i++) {   // and a sky full of the ones that miss
        const float u = time * 0.55f + i * 0.377f, f = u - floorf(u); const int c = (int)floorf(u); if (f > 0.55f) continue; const vec3 a = eye + V((h01(i, c, 971) - 0.5f) * 700, 230 + 130 * h01(i, c, 972), 300 + 250 * h01(i, c, 973)), v = V((h01(i, c, 974) - 0.5f) * 260, -210, -90); const vec3 h = a + v * f; Shine sh(1.3f); ribbon(h, h - v * (0.10f + 0.12f * f), 1.1f, V(1.9f, 1.2f, 0.5f), eye, 0); }
    for (auto& b : EMBERS) { if (len(b.p - eye) > 170) continue; const float hot_ = expf(-b.t * 0.35f); boulder(b.p, b.r, 0.85f, b.seed, false, V(0.22f, 0.18f, 0.17f)); { Shine sh(0.25f + 1.5f * hot_); for (int i = 0; i < 9; i++) { const float a = i * 2.4f, y = 0.10f + 0.07f * i; const float q = sqrtf(tmax(0.0f, 1 - y * y)); const vec3 n = V(cosf(a) * q, y, sinf(a) * q); vec3 t = norm(cross(n, V(0, 1, 0.1f))), c = cross(n, t), o = b.p + cmul(n, V(1, 0.85f, 1)) * (b.r * 0.98f); flatTri(o - t * (b.r * 0.30f), o + t * (b.r * 0.30f) + c * (b.r * 0.05f), o + c * (b.r * 0.10f), V(1.0f, 0.30f + 0.3f * hot_, 0.06f)); } }
        if (b.t < 12) addLight(b.p + V(0, 1, 0), 9, V(1.2f, 0.42f, 0.10f) * (hot_ * lit)); }
    for (auto& r : ROLLERS) { const size_t v0 = g_wv.size(); boulder(r.p, r.r, 0.92f, r.seed, true, V(0.50f, 0.48f, 0.47f)); const vec3 ax = norm(cross(V(0, 1, 0), r.v)); for (size_t i = v0; i < g_wv.size(); i++) { WV& v = g_wv[i]; const vec3 p = rotAxis(V(v.x, v.y, v.z) - r.p, ax, r.rot) + r.p; v.x = p.x; v.y = p.y; v.z = p.z; } shadowBlob(r.p.x, r.p.z, r.r * 1.1f, 0.6f); }
    for (auto& w : WRECKS) { Enemy e = w.e; e.burnT = 0.35f; e.flinch = 0; drawEnemy(e); }
}
