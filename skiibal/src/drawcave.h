// drawcave.h - what an ice cave looks like: the shell of blue ice, the snow on top of it, its two mouths, the pillars, crystals and
// icicles. The shell never changes, so it's built once per cave and copied. caveTint marks everything inside one, which world.frag
// then lights as a cave. Included by draw.h, before drawWorld.
#pragma once

struct CaveMesh { bool valid; int k, mtn; u32 seed; std::vector<WV> v; }; static CaveMesh g_caveMesh[2] = {};
static void clearCaveMesh() { for (auto& m : g_caveMesh) m.valid = false; }
static const vec3 CRYSTAL[5] = { { 0.20f, 0.85f, 1.0f }, { 0.30f, 0.45f, 1.0f }, { 0.62f, 0.32f, 1.0f }, { 0.22f, 1.0f, 0.68f }, { 1.0f, 0.36f, 0.80f } };
static const int NCLUSTER = 15;
// where a bunch of crystals grows: along the foot of the walls, on alternating sides
static void clusterAt(const Site& s, int i, vec3& at, vec3& in, vec3& col, float& size) {
    const float z = s.z - CAVEF + 13 + (i + 0.6f * h01(s.k, i, 931)) * (2 * CAVEF - 26) / NCLUSTER, sg = (i + s.k) & 1 ? 1.0f : -1.0f, u = (caveW(s, z) - 0.75f) * sg; const float x = pathX(z) + u;
    at = V(x, landH(x, z) - 0.1f, z); in = V(-sg, 0, 0); col = CRYSTAL[(int)(h01(s.k, i / 3, 932) * 4.99f)]; size = 0.7f + 0.75f * h01(s.k, i, 933); }
static void toIce(size_t v0, float through, int flag) {   // turns what was just drawn into glacier ice
    for (size_t i = v0; i < g_wv.size(); i++) { WV& v = g_wv[i]; v.lk = (u8)(L_FLAT | (K_ICE | flag) << 4); v.a = cb8(through); } }
// a six-sided crystal: every face its own shade, a pale tip
static void crystal(const vec3& a, const vec3& d, float l, float r, const vec3& col, float shine) {
    const vec3 x = norm(cross(d, fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0))), y = cross(d, x), m = a + d * (l * 0.78f), t = a + d * l; Shine sh(shine); auto P_ = [&](int i, const vec3& c, float w) { const float q = i * PI / 3; return c + x * (cosf(q) * w) + y * (sinf(q) * w); };
    for (int i = 0; i < 6; i++) { const float k = 0.34f + 0.50f * ((i * 5) % 6) / 5.0f; const vec3 c = col * k, p = P_(i, a, r * 0.8f), q = P_(i + 1, a, r * 0.8f), u = P_(i, m, r), v = P_(i + 1, m, r); flatTri(p, q, v, c); flatTri(p, v, u, c); flatTri(u, v, t, mix(c, V(1, 1, 1), 0.35f)); }
}
static void buildCave(const Site& s, std::vector<WV>& out) {
    const size_t v0 = g_wv.size(); const int NZ = 66, NA = 24; const float z0 = s.z - CAVEF, z1 = s.z + CAVEF, dz = (z1 - z0) / NZ; static vec3 g[67][25], n[67][25]; static float len_[67][25];
    // the arch, dented all over
    auto arch = [&](float z, int i) { const float W = caveW(s, z), H = caveH(s, z), a = PI * i / NA, c = cosf(a), sn = sinf(a), u = (W + 0.6f) * (c < 0 ? -1 : 1) * powf(fabsf(c), 0.77f), y = H * powf(tmax(sn, 0.0f), 0.9f), b = 1.5f * (vn2(a * 4.2f + 50, z * 0.16f, 941) - 0.35f) + 0.5f * vn2(a * 11 + 9, z * 0.45f, 942), k = tmin(1.0f, sn * 2.5f) * smooth(0, 5, tmin(z - z0, z1 - z)); return V(pathX(z) + u * (1 - k * b / (W + 1)), caveY(z) - 0.6f * (1 - tmin(1.0f, sn * 4)) + y * (1 - k * b / H), z); };
    for (int j = 0; j <= NZ; j++) for (int i = 0; i <= NA; i++) { g[j][i] = arch(z0 + j * dz, i); len_[j][i] = i ? len_[j][i - 1] + len(g[j][i] - g[j][i - 1]) : 0; }
    for (int j = 0; j <= NZ; j++) for (int i = 0; i <= NA; i++) { const vec3 a = g[j][tmin(NA, i + 1)] - g[j][tmax(0, i - 1)], b = g[tmin(NZ, j + 1)][i] - g[tmax(0, j - 1)][i]; vec3 m = norm(cross(a, b)); const vec3 in = V(pathX(g[j][i].z), g[j][NA / 2].y * 0.4f + g[j][0].y * 0.6f, g[j][i].z) - g[j][i]; if (dot(m, in) < 0) m = -m; n[j][i] = m; }
    auto ice = [&](int j, int i) { const vec3& p = g[j][i]; const float u = p.x - pathX(p.z), d = p.z - s.z, sn = sinf(PI * i / NA), window = expf(-(d * d) / 70 - (u * u) / 42), th = 0.035f + 0.05f * sn * vn2(p.x * 0.09f, p.z * 0.06f, 943) + 0.75f * window * smooth(0.5f, 0.9f, sn); return mkv(p, len_[j][i], p.z, L_FLAT, V(1, 1, 1) * (0.82f + 0.36f * vn2(p.x * 0.12f + 3, p.z * 0.10f, 944)), th, n[j][i], K_ICE | K_CAVE); };
    for (int j = 0; j < NZ; j++) for (int i = 0; i < NA; i++) quadv(ice(j, i), ice(j, i + 1), ice(j + 1, i + 1), ice(j + 1, i));
    // the snow on top of it
    const int NR = 44, NU = 14; auto roof = [&](float z, float q) { const float W = caveW(s, z), u = (W + 6.5f) * q; return V(pathX(z) + u, caveY(z) + caveRoof(u, W, caveH(s, z)) + 1.6f * (vn2(u * 0.12f + 7, z * 0.09f, 945) - 0.5f) * (1 - q * q) + 0.2f, z); };
    auto top = [&](float z, float q) { const vec3 p = roof(z, q), a = roof(z, q + 0.03f) - roof(z, q - 0.03f), b = roof(z + 0.7f, q) - roof(z - 0.7f, q); vec3 m = norm(cross(b, a)); if (m.y < 0) m = -m; return mkv(p, p.x / 6, p.z / 6, L_POWDER, cmul(V(0.97f, 0.98f, 1.0f), MT.snow), 1, m, K_SNOW); };
    for (int j = 0; j < NR; j++) for (int i = 0; i < NU; i++) { const float a = lerpf(z0 - 1.6f, z1 + 1.6f, j / (float)NR), b = lerpf(z0 - 1.6f, z1 + 1.6f, (j + 1) / (float)NR), p = i * 2.0f / NU - 1, q = (i + 1) * 2.0f / NU - 1; quadv(top(a, p), top(a, q), top(b, q), top(b, p)); }
    // the two mouths: a thick, broken lip of ice from the arch up to the snow
    for (int e = 0; e < 2; e++) {
        const float z = e ? z1 : z0, d = e ? 1.0f : -1.0f; const int R = 5; vec3 f[6][25]; for (int i = 0; i <= NA; i++) { const float a = PI * i / NA, c = cosf(a), q = (c < 0 ? -1 : 1) * powf(fabsf(c), 0.77f); const vec3 A = g[e ? NZ : 0][i], B = roof(z + d * 1.5f, q); for (int r = 0; r <= R; r++) { const float t = r / (float)R; f[r][i] = mix(A, B, t) + V(0, 0, d * (1.9f * sinf(t * PI) * (0.45f + 0.9f * vn2(i * 0.55f, r * 0.8f + e * 9, 946)))); } }
        auto lip = [&](int r, int i) { const vec3 a = f[r][tmin(NA, i + 1)] - f[r][tmax(0, i - 1)], b = f[tmin(R, r + 1)][i] - f[tmax(0, r - 1)][i]; vec3 m = norm(cross(a, b)); if (m.z * d < 0) m = -m; const vec3& p = f[r][i]; return mkv(p, len_[0][i] + s.k * 7, r * 1.1f + p.y * 0.35f, L_FLAT, mix(V(1, 1, 1), V(1.0f, 1.0f, 1.0f) * 0.86f, h01(i, r, 947)), r ? 0.10f : 0.16f, m, K_ICE); };
        // snow hangs over the top of it in a ragged edge
        auto snow = [&](int r, int i) { const vec3& p = f[r][i]; const vec3 c = cmul(V(0.97f, 0.98f, 1.0f), MT.snow), m = norm(V(0, 0.95f, d * 0.31f));   // (any steeper and the shader shows rock)
 return mkv(p, p.x / 6, (p.z + p.y) / 6, L_POWDER, c, 1, m, K_SNOW); };
        for (int i = 0; i < NA; i++) { const int line = 2 + (int)(2.6f * vn2(i * 0.6f + s.k * 3, e * 5.0f, 953)); for (int r = 0; r < R; r++) { if (r >= line) quadv(snow(r, i), snow(r, i + 1), snow(r + 1, i + 1), snow(r + 1, i)); else quadv(lip(r, i), lip(r, i + 1), lip(r + 1, i + 1), lip(r + 1, i)); } }
        const size_t v1 = g_wv.size(); for (int i = 0; i < 44; i++) { const float q = 0.14f + 0.72f * (i + 0.7f * h01(s.k * 2 + e, i, 948)) / 44, a = q * NA; const int ia = tmin(NA - 1, (int)a); const vec3 p = mix(f[0][ia], f[0][ia + 1], a - ia) + V(0, 0.12f, d * 0.25f * h01(i, e, 949)); const float l = 0.35f + 1.9f * powf(h01(s.k * 2 + e, i, 950), 2.2f); spike(p, p - V(0, l, 0), 0.05f + 0.055f * l, V(1, 0, 0), V(1, 1, 1), L_FLAT, 5); } toIce(v1, 0.22f, 0);   // a fringe of icicles
    }
    // pillars, spreading out where they meet the floor and the ceiling
    for (int i = 0; i < CPILLARS; i++) { const Pillar p = cavePillar(s, i); const float y0 = landH(p.x, p.z) - 0.4f, y1 = caveY(p.z) + caveCeil(p.x - pathX(p.z), caveW(s, p.z), caveH(s, p.z)) + 0.5f, l = y1 - y0; Knot k[7]; static const float T[7] = { 0, 0.05f, 0.16f, 0.42f, 0.68f, 0.88f, 1 }, S[7] = { 1.75f, 1.30f, 1.02f, 0.80f, 0.98f, 1.55f, 2.7f }; for (int q = 0; q < 7; q++) { const float w = p.r * S[q] * (0.92f + 0.16f * h01(i, q, 951)); k[q] = { V(p.x + (h01(i, q, 952) - 0.5f) * 0.25f, y0 + l * T[q], p.z), w, w }; } const size_t v1 = g_wv.size(); limb(k, 7, V(1, 0, 0), V(1, 1, 1), L_FLAT, 1, 12); toIce(v1, 0.10f, K_CAVE); for (size_t q = v1; q < g_wv.size(); q++) std::swap(g_wv[q].u, g_wv[q].v); }   // (the grit runs up them, not round them)
    // crystals
    for (int i = 0; i < NCLUSTER; i++) { vec3 at, in, col; float sz; clusterAt(s, i, at, in, col, sz); const int m = 5 + (int)(4 * h01(s.k, i, 934)); for (int q = 0; q < m; q++) { const float a = h01(i, q, 935), b = h01(i, q, 936) - 0.5f; crystal(at + V(b * 0.5f, 0, (a - 0.5f) * 2.0f * sz), norm(in * (0.25f + 0.7f * h01(i, q, 937)) + V(0, 1, (a - 0.5f) * 1.5f)), sz * (0.6f + 1.4f * h01(i, q, 938)), sz * (0.09f + 0.09f * h01(i, q, 939)), col, 1.0f * clampf(T_CAVEGLOW, 0.2f, 1.3f)); } }
    out.assign(g_wv.begin() + v0, g_wv.end()); g_wv.resize(v0);
}
static void drawIcicle(const vec3& top, float l, float r, const vec3& lean) {
    const size_t v0 = g_wv.size(); Knot k[5] = { { top + V(0, 0.15f, 0), r * 1.9f, r * 1.9f }, { top - V(0, l * 0.10f, 0), r, r }, { top - V(0, l * 0.45f, 0) + lean * 0.4f, r * 0.70f, r * 0.70f }, { top - V(0, l * 0.75f, 0) + lean * 0.7f, r * 0.38f, r * 0.38f }, { top - V(0, l, 0) + lean, 0.012f, 0.012f } }; limb(k, 5, V(1, 0, 0), V(1, 1, 1), L_FLAT, 1, 7); toIce(v0, 0.20f, K_CAVE);
}
static void drawCave(const Site& s, const vec3& eye, float time) {
    CaveMesh& m = g_caveMesh[s.k & 1]; if (!m.valid || m.k != s.k || m.seed != g_seed || m.mtn != g_mtn) { m.valid = true; m.k = s.k; m.seed = g_seed; m.mtn = g_mtn; buildCave(s, m.v); }
    g_wv.insert(g_wv.end(), m.v.begin(), m.v.end()); if (s.z + CAVEF < eye.z - 20) return;
    for (int i = 0; i < NICICLE; i++) { Hang h; if (hangAt(s, i, h) && h.top.z > eye.z - 12) drawIcicle(h.top, h.len, h.r, V(0, 0, 0)); }
    for (int i = 0; i < NCLUSTER; i++) { vec3 at, in, col; float sz; clusterAt(s, i, at, in, col, sz); if (at.z < eye.z - 16 || at.z > eye.z + 130) continue; addLight(at + in * 1.3f + V(0, 1.2f, 0), 10 + 6 * sz, col * ((0.85f + 0.12f * sinf(time * 0.9f + i * 1.7f)) * T_CAVEGLOW * T_LAMPX)); }
    if (s.z > eye.z - 30) { const vec3 day = cmul(V(g_env.amb[0], g_env.amb[1], g_env.amb[2]) * 0.9f + g_keyCol * 0.8f, V(0.62f, 0.92f, 1.0f)); addLight(V(pathX(s.z), caveY(s.z) + caveH(s, s.z) * 0.62f, s.z), 26, day * 0.85f); }   // daylight under the thin roof of the hall
}
static void drawIcicles() { for (auto& c : ICICLES) drawIcicle(c.p + (c.shake > 0 ? V(rnd(-.04f, .04f), 0, rnd(-.04f, .04f)) : V(0, 0, 0)), c.len, c.r, V(0, 0, 0)); }

// under a cave's roof?
static bool underIce(float x, float y, float z) { const Site* s = caveIn(z); if (!s) return false; const float u = x - pathX(z), W = caveW(*s, z), H = caveH(*s, z); return fabsf(u) < W + 3 && y < caveY(z) + caveRoof(u, W, H) - 1.6f; }
// tells the shader where the caves are, and marks everything that's inside one
static void caveTint(const vec3& eye) {
    int nc = 0; for (auto& c : g_env.cave) c[0] = c[1] = c[2] = c[3] = 0;
    const int k0 = (int)floorf(eye.z / SSEG); for (int o = 0; o < 3 && nc < 2; o++) { const int k = k0 + (o == 0 ? 0 : o == 1 ? 1 : -1); const Site& s = siteOf(k); if (s.kind != H_CAVE) continue; float* c = g_env.cave[nc++]; c[0] = s.z - CAVEF - eye.z; c[1] = s.z + CAVEF - eye.z; c[2] = s.z - eye.z; c[3] = 1;
        struct Row { float px, y, w, h; }; static Row R[168]; const float z0 = s.z - CAVEF; const int N = (int)(2 * CAVEF) + 1; for (int i = 0; i <= N; i++) { const float z = z0 + i, W = caveW(s, z); R[i] = { pathX(z), caveY(z), W + 3, caveH(s, z) + 3 }; }
        for (WV& v : g_wv) { const float dz = v.z - z0; if (dz < 0 || dz > 2 * CAVEF || (v.lk & 0x80)) continue; const int i = (int)dz; const float t = dz - i; const Row &a = R[i], &b = R[i + 1]; const float u = v.x - lerpf(a.px, b.px, t), w = lerpf(a.w, b.w, t); if (fabsf(u) > w) continue; if (v.y < lerpf(a.y, b.y, t) + lerpf(a.h, b.h, t) * (1 - 0.30f * (u / w) * (u / w)) - 1.6f) v.lk |= K_CAVE << 4; }
        // the kind comes from one corner, so a big triangle of the bank that starts inside has to be marked at all three
        for (size_t t = 0; t + 2 < g_wv.size(); t += 3) { WV* q = &g_wv[t]; const int m = (q[0].lk >> 7) + (q[1].lk >> 7) + (q[2].lk >> 7); if (m == 0 || m == 3) continue;
            for (int i = 0; i < 3; i++) { const float dz = q[i].z - z0; if (!(q[i].lk & 0x80) || dz < 0 || dz > 2 * CAVEF) continue; const Row& a = R[(int)dz]; if (fabsf(q[i].x - a.px) < a.w - 1.8f) { for (int j = 0; j < 3; j++) q[j].lk |= K_CAVE << 4; break; } } } }
}
