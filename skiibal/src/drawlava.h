// drawlava.h - what the lava looks like: the pits and streams with the snow charred and melted back round them, bombs in the air, and the
// falls that pour through the roof of a lava cave. The molten surface itself is K_LAVA in world.frag; the volcano is in sky.frag.
// Included by draw.h, before drawWorld.
#pragma once

static const float LAVADEEP = 0.30f;
static WV rimV(float x, float z, int ring, u32 id) {
    static const float DROP[4] = { -LAVADEEP - 0.04f, -0.05f, 0.035f, 0.035f }; static const float K[4] = { 0, 0.42f, 0.80f, 1 }; const float px = pathX(z), adx = fabsf(x - px); const TerrCell& t = terr((int)floorf(x / GC + 0.5f), (int)floorf(z / GC + 0.5f));
    const int layer = t.k == 3 ? L_FLAT : t.k == 2 ? L_PACKED : adx < 15 ? L_CORD : L_POWDER; const float n = 0.75f + 0.5f * vn2(x * 1.3f, z * 1.3f, 991 + (id & 3)); const vec3 soot = V(0.10f, 0.075f, 0.07f), c = ring == 3 ? t.c : mix(soot, t.c, clampf(K[ring] * n, 0, 1));
    return mkv(V(x, meshH(x, z) + DROP[ring], z), (layer == L_CORD ? x - px : x) / 6, z / 6, layer, c, t.vis, t.n, K_SNOW);
}
static const float RIMW[4] = { 0, 0.45f, 1.5f, 3.3f };
static void drawPool(const LavaPool& p, const vec3& eye, float lit, float time) {
    const float R = poolR(p); if (R < 0.15f) return; const float dist = len(V(p.x, eye.y, p.z) - eye), heat = cooling(p.t, p.life); if (dist > 230) return; const int N = dist < 70 ? 22 : 12; const float y = meshH(p.x, p.z) - LAVADEEP;
    auto rad = [&](int i) { const float a = (i % N) * 2 * PI / N; return R * (0.86f + 0.13f * sinf(a * 3 + (p.id & 15)) + 0.09f * sinf(a * 5 + (p.id >> 4 & 15))); };
    WV last[4], cur[4]; const WV mid = mkv(V(p.x, y + 0.02f, p.z), p.x, p.z, L_FLAT, V(0, 0.5f, 0), heat, V(0, 1, 0), K_LAVA); WV le = mid, ce = mid;
    for (int i = 0; i <= N; i++) { const float a = i * 2 * PI / N, r = rad(i), ca = cosf(a), sa = sinf(a); for (int q = 0; q < 4; q++) cur[q] = rimV(p.x + ca * (r + RIMW[q]), p.z + sa * (r + RIMW[q]), q, p.id);
        const float ex = p.x + ca * (r + 0.05f), ez = p.z + sa * (r + 0.05f); ce = mkv(V(ex, meshH(ex, ez) - LAVADEEP, ez), ex, ez, L_FLAT, V(0, 1, 0), heat * 0.9f, V(0, 1, 0), K_LAVA);
        if (i) { WV* o = wvGrow(3); o[0] = mid; o[1] = le; o[2] = ce; for (int q = 0; q < 3; q++) quadv(last[q], last[q + 1], cur[q + 1], cur[q]); } for (int q = 0; q < 4; q++) last[q] = cur[q]; le = ce; }
    if (dist < 120 && heat > 0.05f) addLight(V(p.x, y + 1.3f, p.z), 7 + R * 2.2f, V(1.5f, 0.45f, 0.08f) * (heat * lit * (0.9f + 0.1f * sinf(time * 5 + p.x))));
}
static void drawRun(const LavaRun& r, float front, float heat, u32 id, const vec3& eye, float lit, float time, float speed) {
    if (r.z1 < eye.z - 60 || r.z0 > eye.z + 260) return; float at = 0, lit_ = 0; WV L[4], Rr[4], S[3]; bool have = false;
    for (int i = 0; i < r.n; i++) {
        float x = r.x[i], z = r.z[i]; const int a = tmax(0, i - 1), b = tmin(r.n - 1, i + 1); vec3 d = norm(V(r.x[b] - r.x[a], 0, r.z[b] - r.z[a])); bool end = i == r.n - 1; if (i) { const float l = hypotf(x - r.x[i - 1], z - r.z[i - 1]); if (at + l >= front) { const float t = clampf((front - at) / l, 0.02f, 1); x = lerpf(r.x[i - 1], x, t); z = lerpf(r.z[i - 1], z, t); at = front; end = true; } else at += l; }
        const vec3 s = V(d.z, 0, -d.x); const float W = runW(r, x, z), w = end ? 0.12f : i == 0 ? W * 0.4f : tmin(W, 0.35f + (front - at) * 0.6f), wl = w * (0.9f + 0.25f * vn1(at * 0.7f, 992)), wr = w * (0.9f + 0.25f * vn1(at * 0.7f + 40, 993));
        WV l2[4], r2[4], s2[3]; for (int q = 0; q < 4; q++) { l2[q] = rimV(x - s.x * (wl + RIMW[q]), z - s.z * (wl + RIMW[q]), q, id); r2[q] = rimV(x + s.x * (wr + RIMW[q]), z + s.z * (wr + RIMW[q]), q, id); }
        for (int q = 0; q < 3; q++) { const float u = q == 0 ? -wl - 0.05f : q == 1 ? 0.0f : wr + 0.05f; const vec3 p = V(x + s.x * u, 0, z + s.z * u); s2[q] = mkv(V(p.x, meshH(p.x, p.z) - LAVADEEP + (q == 1 ? 0.03f : 0), p.z), u, at, L_FLAT, V(speed, q == 1 ? 0.5f : 1.0f, 0), heat, V(0, 1, 0), K_LAVA); }
        if (have) { quadv(S[0], S[1], s2[1], s2[0]); quadv(S[1], S[2], s2[2], s2[1]); for (int q = 0; q < 3; q++) { quadv(L[q], L[q + 1], l2[q + 1], l2[q]); quadv(Rr[q], Rr[q + 1], r2[q + 1], r2[q]); } }
        if (end) for (int q = 0; q < 3; q++) quadv(l2[q], l2[q + 1], r2[q + 1], r2[q]);
        for (int q = 0; q < 4; q++) { L[q] = l2[q]; Rr[q] = r2[q]; } for (int q = 0; q < 3; q++) S[q] = s2[q]; have = true;
        if (at >= lit_ && z > eye.z - 14 && z < eye.z + 120 && heat > 0.05f) { lit_ = at + 11; addLight(V(x, meshH(x, z) + 1.4f, z), 13, V(1.45f, 0.43f, 0.08f) * (heat * lit * (0.9f + 0.1f * sinf(time * 4 + at)))); }
        if (end) break; }
}
static void drawLavaFall(const Site& s, float z, float sg, const vec3& eye, float time) {   // out of a crack in the roof, down into the stream
    const CaveRow q = rowAt(s, rowsOf(s), z); const CaveLava& c = caveLava(s); const LavaRun& r = c.r[0]; float x = q.px + sg * (q.w - 6); for (int i = 0; i + 1 < r.n; i++) if (r.z[i] <= z && r.z[i + 1] > z) x = r.x[i];
    const float y1 = q.y + caveCeil(x - q.px, q.w, q.h) + 0.4f, y0 = meshH(x, z) - LAVADEEP; vec3 e = flatv(eye - V(x, 0, z)); e = norm(e); const vec3 R = V(e.z, 0, -e.x); const int N = 9; WV la = {}, lb = {}, lm = {};
    for (int i = 0; i <= N; i++) { const float t = i / (float)N, y = lerpf(y1, y0, t), w = 0.42f + 0.20f * sinf(t * 9 - time * 6) * t + 0.55f * powf(t, 6.0f), o = 0.10f * sinf(t * 7 - time * 4); const vec3 m = V(x, y, z) + R * o; const float v = t * (y1 - y0);
        const WV a = mkv(m - R * w, -w, v, L_FLAT, V(1, 1, 0), 1, e, K_LAVA), b = mkv(m + R * w, w, v, L_FLAT, V(1, 1, 0), 1, e, K_LAVA), mm = mkv(m + e * (w * 0.5f), 0, v, L_FLAT, V(1, 0.2f, 0), 1, e, K_LAVA); if (i) { quadv(la, lm, mm, a); quadv(lm, lb, b, mm); } la = a; lb = b; lm = mm; }
    addLight(V(x, y0 + 2.5f, z) + e * 1.5f, 24, V(1.6f, 0.50f, 0.10f) * (T_CAVEGLOW * T_LAMPX)); if (rnd() < 0.35f && g_state == ST_PLAY && len(V(x, y0, z) - eye) < 70) lavaSpit(V(x, y0 + 0.4f, z), 1, 4);
}
static vec3 bombAt(const Bomb& b, float k) { return mix(b.from, b.to, k) + V(0, 4 * 46 * k * (1 - k), 0); }
static void drawLava(const Cam& cam, float time) {
    const vec3 eye = cam.eye; const float lit = (0.45f + 0.55f * g_lamps) * T_LAMPX; for (auto& p : POOLS) drawPool(p, eye, lit, time);
    for (auto& f : FLOWS) drawRun(f.r, f.front, cooling(f.t, f.life), f.id, eye, lit, time, f.front < f.r.len ? 1.0f : 0.55f);
    for (int k = (int)floorf((eye.z - 60) / SSEG); k <= (int)floorf((eye.z + 250) / SSEG); k++) { const Site& s = siteOf(k); if (s.kind != H_CAVE || !s.lava) continue; const CaveLava& c = caveLava(s); for (int i = 0; i < c.n; i++) drawRun(c.r[i], 1e9f, 1, (u32)i, eye, T_CAVEGLOW * T_LAMPX * 0.9f, time, 0.6f); for (float z : c.fall) if (z > eye.z - 20 && z < eye.z + 190) drawLavaFall(s, z, c.sg, eye, time); }
    for (auto& m : BOMBS) {   // tumbling lumps, white hot, trailing smoke
        const float k = clampf(m.t / m.T, 0, 1), R = 3.4f + m.r; const vec3 p = bombAt(m, k); { Shine sh(1.2f); for (int i = 0; i < 6; i++) ribbon(bombAt(m, tmax(0.0f, k - i * 0.022f)), bombAt(m, tmax(0.0f, k - (i + 1) * 0.022f)), m.r * (0.75f - i * 0.11f), mix(V(2.0f, 1.1f, 0.35f), V(0.9f, 0.14f, 0.04f), i / 5.0f), eye, 0.3f); sphere(p, m.r * (0.9f + 0.12f * sinf(time * 23 + m.r * 9)), V(2.4f, 1.3f, 0.4f), 7); }
        for (int i = 0; i < 9; i++) { const float u = time * 1.2f + i * 0.111f, f = u - floorf(u); puff(bombAt(m, tmax(0.0f, k - 0.05f - 0.22f * f)) + V(sinf(i * 9.0f), cosf(i * 7.0f), 0) * (1.3f * f), m.r * (0.5f + 0.9f * f) * (1 - f * 0.6f), V(0.17f, 0.15f, 0.15f), cam, i, 1.4f - 1.3f * f); }
        const float pulse = fmodf(m.t * (2 + 5 * k), 1.0f); { Shine sh(0.7f + 0.6f * k); const vec3 c = mix(V(1.0f, 0.25f, 0.04f), V(1.0f, 0.75f, 0.3f), pulse < 0.5f ? 0.0f : 0.5f); snowRing(m.to, R - 0.3f, R, c); snowRing(m.to, R * (1 - k) * 0.95f, R * (1 - k) * 0.95f + 0.24f, c); }
        addLight(p, 30, V(1.6f, 0.7f, 0.2f) * lit); }
}
