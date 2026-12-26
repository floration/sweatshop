// mesh.h - simple solids, the four courses as geometry, and the four craft
#pragma once
#include "ui.h"
#include "craft.h"

typedef std::vector<Vtx> Mesh;
struct Theme { u32 fog, sky, ink, ground, road, wall, wall2, craft, craft2; float fogK, clouds; };
static const Theme THEMES[KINDS] = {
    { 0xF3E6CC, 0xE9A23B, 0x5A4A8C, 0xE8B44A, 0x33538C, 0xF6EEDB, 0xE4513D, 0xE4513D, 0xF6EEDB, 0.0022f, 0.0f },
    { 0xD5EBDD, 0x58B09A, 0x4B4A86, 0x58A878, 0xEBDDBA, 0x9C3550, 0xF4E9D2, 0xE8AE2E, 0xB9781F, 0.0022f, 1.0f },
    { 0xF2CFC4, 0x6C4FA0, 0x5B3F93, 0x6C4FA0, 0xEE7F8E, 0xF6EEDB, 0x3E9AA6, 0x2F9FA8, 0xF7E9B0, 0.0024f, 1.0f },
    { 0xF7DCC6, 0x5FA5C4, 0x3E5A94, 0x2F7E9C, 0xE4513D, 0xE4513D, 0xF6EEDB, 0xE4513D, 0xF6EEDB, 0.0013f, 1.0f } };
static inline vec3 hexV(u32 h) { return V((h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f); }

struct Builder {
    Mesh& m; Builder(Mesh& q) : m(q) {}
    static Vtx vt(vec3 p, vec3 n, u32 c, int mat, float u, float v) { Vtx x; x.x = p.x; x.y = p.y; x.z = p.z; x.u = u; x.v = v; x.r = c >> 16; x.g = c >> 8; x.b = c; x.m = mat; x.nx = (i8)(clampf(n.x, -1, 1) * 127); x.ny = (i8)(clampf(n.y, -1, 1) * 127); x.nz = (i8)(clampf(n.z, -1, 1) * 127); x.pad = 0; return x; }
    void tri(vec3 a, vec3 b, vec3 c, vec3 n, u32 col, int mat = M_FLAT) { m.push_back(vt(a, n, col, mat, 0, 0)); m.push_back(vt(b, n, col, mat, 0, 0)); m.push_back(vt(c, n, col, mat, 0, 0)); }
    void quadN(vec3 a, vec3 b, vec3 c, vec3 d, vec3 na, vec3 nb, vec3 nc, vec3 nd, u32 col, int mat, float u0, float v0, float u1, float v1) { Vtx A = vt(a, na, col, mat, u0, v0), B = vt(b, nb, col, mat, u1, v0), K = vt(c, nc, col, mat, u1, v1), D = vt(d, nd, col, mat, u0, v1); m.push_back(A); m.push_back(B); m.push_back(K); m.push_back(A); m.push_back(K); m.push_back(D); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, u32 col, int mat = M_FLAT, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) { quadN(a, b, c, d, n, n, n, n, col, mat, u0, v0, u1, v1); }
    // box: middle and three half axes
    void box(vec3 c, vec3 x, vec3 y, vec3 z, u32 col, int mat = M_FLAT) { vec3 a[3] = { x, y, z }; for (int i = 0; i < 3; i++) for (int s = -1; s < 2; s += 2) { vec3 n = a[i] * (float)s, p = a[(i + 1) % 3], q = a[(i + 2) % 3]; quad(c + n - p - q, c + n + p - q, c + n + p + q, c + n - p + q, norm(n), col, mat, 0, 0, 1, 1); } }
    void beam(vec3 a, vec3 b, float w, u32 col, int mat = M_FLAT) { vec3 d = b - a; if (len(d) < 1e-3f) return; vec3 x = norm(fabsf(norm(d).y) > 0.95f ? cross(d, V(1, 0, 0)) : cross(d, UP)), y = norm(cross(x, d)); box((a + b) * 0.5f, x * w, y * w, d * 0.5f, col, mat); }
    // turned on a lathe: pairs of radius and height along axis y
    void lathe(vec3 c, vec3 x, vec3 y, vec3 z, const float* rh, int n, int seg, u32 col, int mat = M_FLAT, float uv = 4) { for (int i = 0; i + 1 < n; i++) { float r0 = rh[i * 2], h0 = rh[i * 2 + 1], r1 = rh[i * 2 + 2], h1 = rh[i * 2 + 3], sl = r0 - r1, dh = h1 - h0; for (int k = 0; k < seg; k++) { float a = k * 2 * PI / seg, b = (k + 1) * 2 * PI / seg; vec3 da = x * cosf(a) + z * sinf(a), db = x * cosf(b) + z * sinf(b), na = norm(da * dh + y * sl), nb = norm(db * dh + y * sl); quadN(c + da * r0 + y * h0, c + db * r0 + y * h0, c + db * r1 + y * h1, c + da * r1 + y * h1, na, nb, nb, na, col, mat, k * uv / seg, h0, (k + 1) * uv / seg, h1); } } }
    void torus(vec3 c, vec3 x, vec3 z, float R, float r, int seg, int tube, u32 col, int mat = M_FLAT, float uv = 0) { vec3 y = norm(cross(z, x)); for (int k = 0; k < seg; k++) { float a = k * 2 * PI / seg, b = (k + 1) * 2 * PI / seg; vec3 da = x * cosf(a) + z * sinf(a), db = x * cosf(b) + z * sinf(b); for (int j = 0; j < tube; j++) { float p = j * 2 * PI / tube, q = (j + 1) * 2 * PI / tube; vec3 n0 = da * cosf(p) + y * sinf(p), n1 = db * cosf(p) + y * sinf(p), n2 = db * cosf(q) + y * sinf(q), n3 = da * cosf(q) + y * sinf(q); quadN(c + da * R + n0 * r, c + db * R + n1 * r, c + db * R + n2 * r, c + da * R + n3 * r, n0, n1, n2, n3, col, mat, uv * k / seg, 0, uv * (k + 1) / seg, 0); } } }
    void shadow(vec3 c, vec3 x, vec3 z, float tone, u32 col) { vec3 n = V(0, 1, 0); int seg = 20; for (int k = 0; k < seg; k++) { float a = k * 2 * PI / seg, b = (k + 1) * 2 * PI / seg; Vtx A = vt(c, n, col, M_TONE, tone, 0), B = vt(c + x * cosf(a) + z * sinf(a), n, col, M_TONE, tone * 0.45f, 0), D = vt(c + x * cosf(b) + z * sinf(b), n, col, M_TONE, tone * 0.45f, 0); m.push_back(A); m.push_back(B); m.push_back(D); } }
    void sky(vec3 cam, u32 col) { const int A = 32, B = 16; for (int i = 0; i < B; i++) for (int k = 0; k < A; k++) { float p0 = -PI / 2 + PI * i / B, p1 = p0 + PI / B, a = k * 2 * PI / A, b = a + 2 * PI / A; quad(cam + dirFrom(a, p0) * 3000, cam + dirFrom(b, p0) * 3000, cam + dirFrom(b, p1) * 3000, cam + dirFrom(a, p1) * 3000, UP, col, M_SKY); } }
};

// ---------------------------------------------------------------- the courses
static void courseMesh(const Track& T, Mesh& out) {
    Builder B(out); const Theme& th = THEMES[T.kind]; int n = T.n; u32 r = 4242;
    if (T.kind == TETHER || T.kind == COIN) {
        float gy = T.kind == COIN ? -3.0f : -0.5f; B.quad(V(-1800, gy, -1800), V(1800, gy, -1800), V(1800, gy, 1800), V(-1800, gy, 1800), UP, th.ground, M_GROUND);
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n; float s0 = i * T.ds, s1 = s0 + T.ds, hw = T.hw; vec3 a = T.P[i], b = T.P[j], ra = T.R[i], rb = T.R[j]; bool drop = b.y < a.y - 1; if (drop) { rb = ra; }
            for (int q = 0; q < 10; q++) { float x0 = hw * (q / 5.0f - 1), x1 = hw * ((q + 1) / 5.0f - 1); B.quadN(a + ra * x0, a + ra * x1, b + rb * x1, b + rb * x0, UP, UP, UP, UP, th.road, M_ROAD, x0, s0, x1, s1); }      // narrow strips, so the markings do not shear in the bends
            for (int sd = -1; sd < 2; sd += 2) { u32 c = (i / 4) & 1 ? th.wall : th.wall2; vec3 ia = a + ra * (hw * sd), ib = b + rb * (hw * sd), oa = a + ra * ((hw + 0.9f) * sd), ob = b + rb * ((hw + 0.9f) * sd), h = UP * 1.1f, in = ra * (float)-sd; B.quad(ia, ib, ib + h, ia + h, in, c); B.quad(ia + h, ib + h, ob + h, oa + h, UP, c); vec3 ga = oa, gb = ob; ga.y = gb.y = gy; B.quad(ga, gb, ob + h, oa + h, -in, T.kind == COIN ? 0xC9B98E : c); }
        }
        for (int k = 0; k < 12; k++) for (int q = 0; q < 2; q++) { float x0 = lerpf(-T.hw, T.hw, k / 12.0f), x1 = lerpf(-T.hw, T.hw, (k + 1) / 12.0f); Frame f = T.at(0); vec3 o = f.p + UP * 0.05f + f.t * (q * 1.6f); B.quad(o + f.r * x0, o + f.r * x1, o + f.r * x1 + f.t * 1.6f, o + f.r * x0 + f.t * 1.6f, UP, (k + q) & 1 ? 0x2B2A4C : 0xF6EEDB, M_INK); }
        for (const Post& p : T.posts) if (T.kind == TETHER) { float h = p.corner ? 6.5f : 4.5f, w = p.corner ? 1.3f : 0.8f; vec3 c = V(p.p.x, gy, p.p.z); float a[] = { w * 1.9f, 0, w * 1.7f, 0.8f, w, 1.0f, w, h - 0.8f }; B.lathe(c, V(1, 0, 0), UP, V(0, 0, 1), a, 4, 20, 0xE4513D, M_STRIPE, 3); float b[] = { w, h - 0.8f, w * 1.7f, h - 0.5f, w * 1.7f, h, 0, h + 0.1f }; B.lathe(c, V(1, 0, 0), UP, V(0, 0, 1), b, 4, 20, 0x2B2A4C); }
        for (int i = 0, made = 0; i < 1500 && made < (T.kind == TETHER ? 90 : 110); i++) {      // scenery that keeps off the road: containers on the dock, stacks of coins on the table
            vec3 c = V(-330 + rnd01(r) * 880, gy, -230 + rnd01(r) * 780); bool ok = true; for (int j = 0; j < n && ok; j += 5) ok = Track::len2(T.P[j], c) > T.hw + (T.kind == TETHER ? 17 : 13); if (!ok) continue; made++;
            if (T.kind == TETHER) { static const u32 cc[5] = { 0x33538C, 0xE4513D, 0xF6EEDB, 0x2F9FA8, 0xE9A23B }; int st = 1 + (int)(rnd01(r) * 3.4f); float an = rnd01(r) < 0.7f ? 0 : PI / 2; vec3 x = dirFrom(an, 0), z = cross(x, UP); for (int k = 0; k < st; k++) { u32 col = cc[(int)(rnd01(r) * 5) % 5]; vec3 o = c + UP * (1.5f + k * 3.0f) + x * (rnd01(r) * 1.6f); B.box(o, x * 6.2f, UP * 1.45f, z * 1.4f, col); for (int q = -5; q <= 5; q++) for (int sd = -1; sd < 2; sd += 2) B.box(o + x * (q * 1.12f) + z * (1.42f * sd), x * 0.22f, UP * 1.3f, z * 0.08f, col); } }
            else { int st = 2 + (int)(rnd01(r) * rnd01(r) * 16); float rad = 3 + rnd01(r) * 3; static const u32 cc[3] = { 0xE8AE2E, 0xC9CDD0, 0xC8773A }; u32 col = cc[(int)(rnd01(r) * 3) % 3]; for (int k = 0; k < st; k++) { vec3 o = c + V(rnd01(r) - 0.5f, 0, rnd01(r) - 0.5f) * 0.8f + UP * (k * 0.95f); float a[] = { rad, 0, rad + 0.1f, 0.1f, rad + 0.1f, 0.75f, rad, 0.86f, rad * 0.86f, 0.86f, rad * 0.84f, 0.76f, 0, 0.76f }; B.lathe(o, V(1, 0, 0), UP, V(0, 0, 1), a, 7, 28, col); } }
        }
    } else if (T.kind == MARBLE) {
        int rings = (int)(T.L / Track::PLEN); const int SUB = 2;
        for (int q = 0; q < rings; q++) for (int a = 0; a < Track::PANELS; a++) {
            if (!T.panel(q, a)) continue; for (int k = 0; k < SUB; k++) { float s0 = (q + k / (float)SUB) * Track::PLEN, s1 = q == rings - 1 && k == SUB - 1 ? T.L : s0 + Track::PLEN / SUB; Frame f = T.at(s0), g = T.at(s1 - 1e-3f); float a0 = a * 2 * PI / Track::PANELS, a1 = (a + 1) * 2 * PI / Track::PANELS; vec3 d0 = f.r * cosf(a0) + f.u * sinf(a0), d1 = f.r * cosf(a1) + f.u * sinf(a1), e0 = g.r * cosf(a0) + g.u * sinf(a0), e1 = g.r * cosf(a1) + g.u * sinf(a1); float R = T.hw; B.quadN(f.p + d0 * R, f.p + d1 * R, g.p + e1 * R, g.p + e0 * R, -d0, -d1, -e1, -e0, th.road, M_TUBE, a / (float)Track::PANELS, s0, (a + 1) / (float)Track::PANELS, s1); }
        }
        for (float s = 0; s < T.L; s += 12) { Frame f = T.at(s); B.torus(f.p, f.r, f.u, T.hw + 0.25f, s == 0 ? 0.7f : 0.28f, 40, 6, s == 0 ? 0x2B2A4C : 0xF6EEDB); }
        for (int i = 0, made = 0; i < 900 && made < 60; i++) { vec3 c = V(-330 + rnd01(r) * 700, -190 + rnd01(r) * 330, -190 + rnd01(r) * 560); float rad = 4 + rnd01(r) * rnd01(r) * 26; bool ok = true; for (int j = 0; j < n && ok; j += 5) ok = len(T.P[j] - c) > rad + 26; if (!ok) continue; made++; static const u32 cc[4] = { 0x3E9AA6, 0xF7D9A0, 0xEE7F8E, 0x6C4FA0 }; float a[34]; for (int k = 0; k < 17; k++) { float p = -PI / 2 + PI * k / 16; a[k * 2] = cosf(p) * rad; a[k * 2 + 1] = sinf(p) * rad; } B.lathe(c, norm(V(1, 0.4f, 0)), norm(V(-0.4f, 1, 0)), V(0, 0, 1), a, 17, 28, cc[made % 4]); if (made % 3 == 0) B.torus(c, norm(V(1, 0.3f, 0.1f)), norm(V(-0.1f, 0.1f, 1)), rad * 1.5f, rad * 0.06f, 48, 6, 0xF6EEDB); }
    } else {
        B.quad(V(-3600, 0, -3600), V(3600, 0, -3600), V(3600, 0, 3600), V(-3600, 0, 3600), UP, th.ground, M_SEA);
        for (const Rock& o : T.rocks) { u32 q = (u32)(o.p.x * 7 + 9001); float a[16]; for (int k = 0; k < 8; k++) { float y = k / 7.0f; a[k * 2] = k == 7 ? 0 : o.r * (1 - 0.55f * y) * (k == 0 ? 1.1f : 0.86f + 0.2f * rnd01(q)); a[k * 2 + 1] = k == 0 ? -2 : o.h * (k >= 6 ? (k == 6 ? 0.985f : 1.0f) : y); } float an = rnd01(q) * 6; B.lathe(V(o.p.x, 0, o.p.z), dirFrom(an, 0), UP, cross(dirFrom(an, 0), UP) * -1.0f, a, 7, 9, 0xD9825A); float g[] = { o.r * 0.55f, o.h * 0.94f, o.r * 0.52f, o.h + 1.5f, 0, o.h + 2.5f }; B.lathe(V(o.p.x, 0, o.p.z), dirFrom(an, 0), UP, cross(dirFrom(an, 0), UP) * -1.0f, g, 3, 9, 0x6FAE8A); }
        for (int i = 0; i < T.gates; i++) { Frame f = T.at(i * T.L / T.gates); B.torus(f.p, f.r, f.u, T.hw, 0.55f, 56, 8, i ? 0xE4513D : 0x2B2A4C, M_STRIPE, 16); }
    }
}

// ---------------------------------------------------------------- the craft. mat M_TONE draws one as a see-through ghost
struct Look { vec3 pos, f, u; float roll = 0; vec3 sa, sb, sc; };
static void craftMesh(Builder& B, int kind, const Look& L, u32 c1, u32 c2, bool ghost, float bend = 0) {
    vec3 f = norm(L.f), rt = norm(cross(f, L.u)), up = cross(rt, f); int mat = ghost ? M_TONE : M_FLAT; size_t from = B.m.size();
    if (kind == TETHER) {      // a harbor tug's float: fat ring, glass dome, two cable drums
        vec3 o = L.pos + UP * 0.9f; float hull[] = { 0, -0.55f, 1.35f, -0.5f, 1.85f, -0.05f, 1.75f, 0.35f, 1.2f, 0.62f, 0.95f, 0.62f }; B.lathe(o, rt, up, -f, hull, 6, 28, c1, mat); float dome[] = { 0.98f, 0.6f, 0.86f, 0.98f, 0.5f, 1.3f, 0, 1.42f }; B.lathe(o, rt, up, -f, dome, 4, 24, c2, mat);
        vec3 nose = o + f * 2.7f; for (int s = -1; s < 2; s += 2) { vec3 a = o + rt * (1.35f * s) + f * 0.9f - up * 0.2f, b = o + rt * (1.35f * s) + f * 0.9f + up * 0.3f; B.quad(a, nose - up * 0.15f, nose + up * 0.05f, b, norm(rt * (float)s + f * 0.6f), c1, mat); float d[] = { 0.42f, 0, 0.42f, 0.12f, 0.24f, 0.14f, 0.24f, 0.5f, 0.42f, 0.52f, 0.42f, 0.64f, 0, 0.64f }; B.lathe(o + rt * (1.35f * s) + up * 0.35f - f * 0.1f, rt, up, -f, d, 7, 16, 0x2B2A4C, mat); B.box(o - f * 1.75f + rt * (0.75f * s) + up * 0.25f, rt * 0.24f, up * 0.24f, f * 0.55f, 0x2B2A4C, mat); }
        B.tri(o + rt * 1.35f + f * 0.9f + up * 0.3f, o - rt * 1.35f + f * 0.9f + up * 0.3f, nose + up * 0.05f, up, c1, mat);
    } else if (kind == COIN) {      // spins about its own axis: rt
        float R = Craft::RAD, h = 0.17f; vec3 c = L.pos + up * R, x = up * cosf(L.roll) + f * sinf(L.roll), z = cross(rt, x); float a[] = { 0, -h * 0.6f, R * 0.84f, -h * 0.6f, R * 0.87f, -h, R * 0.985f, -h, R, -h * 0.8f, R, h * 0.8f, R * 0.985f, h, R * 0.87f, h, R * 0.84f, h * 0.6f, 0, h * 0.6f }; B.lathe(c, x, rt, z, a, 10, 48, c1, mat);
        for (int k = 0; k < 48; k++) { float an = k * 2 * PI / 48; vec3 d = x * cosf(an) + z * sinf(an); B.box(c + d * (R + 0.01f), d * 0.03f, rt * (h * 0.7f), norm(cross(d, rt)) * 0.035f, c2, mat); }
        for (int sd = -1; sd < 2; sd += 2) { vec3 o = c + rt * (h * 0.75f * sd); vec3 star[10]; for (int k = 0; k < 10; k++) { float an = k * PI / 5, q = k & 1 ? 0.27f : 0.66f; star[k] = o + (x * cosf(an) + z * sinf(an)) * (R * q); } vec3 top = o + rt * (0.10f * sd); for (int k = 0; k < 10; k++) { vec3 p = star[k], q = star[(k + 1) % 10], nn = norm(cross(q - p, top - p)); if (dot(nn, rt) * sd < 0) nn = -nn; B.tri(p, q, top, nn, k & 1 ? c2 : 0xF7D978, mat); } }
    } else if (kind == MARBLE) {
        const int A = 28, C_ = 14; for (int i = 0; i < C_; i++) for (int k = 0; k < A; k++) { float p0 = -PI / 2 + PI * i / C_, p1 = p0 + PI / C_, a0 = k * 2 * PI / A, a1 = (k + 1) * 2 * PI / A; auto P = [&](float a, float p) { return L.sa * (cosf(a) * cosf(p)) + L.sb * sinf(p) + L.sc * (sinf(a) * cosf(p)); }; vec3 w = P(a0, p0), x = P(a1, p0), y = P(a1, p1), z = P(a0, p1); bool sw = fmodf(k / (float)A * 4 + sinf((i + 0.5f) / C_ * PI * 2) * 0.35f + 1, 1.0f) < 0.45f; B.quadN(L.pos + w, L.pos + x, L.pos + y, L.pos + z, w, x, y, z, sw ? c2 : i == 6 || i == 7 ? 0xE4513D : c1, mat, 0, 0, 1, 1); }
    } else {      // a stretched-cloth crescent on a bent spar, with a keel and a tail
        const int N = 14; vec3 pl[N + 1], pt[N + 1]; for (int i = 0; i <= N; i++) { float x = i / (float)N * 2 - 1, a = fabsf(x); pl[i] = L.pos + rt * (x * 4.6f) + f * (1.7f - 2.5f * a * a) + up * (0.25f + a * a * (0.75f + bend)); pt[i] = L.pos + rt * (x * 4.5f) + f * (-1.1f - 1.0f * a * a + 0.35f * (i & 1)) + up * (0.05f + a * a * (0.85f + bend * 1.2f)); }
        for (int i = 0; i < N; i++) { vec3 nn = norm(cross(pl[i + 1] - pl[i], pt[i] - pl[i])); if (dot(nn, up) < 0) nn = -nn; u32 c = ((i < 7 ? i : 13 - i) & 1) ? c2 : c1; B.quad(pl[i], pl[i + 1], pt[i + 1], pt[i], nn, c, mat); B.beam(pl[i], pl[i + 1], 0.09f, 0x2B2A4C, mat); }
        for (int i = 2; i <= N - 2; i += 2) B.beam(pl[i], pt[i], 0.05f, 0x2B2A4C, mat); B.beam(L.pos + f * 2.3f - up * 0.05f, L.pos - f * 3.2f - up * 0.05f, 0.14f, 0x2B2A4C, mat); vec3 t0 = L.pos - f * 2.4f; B.tri(t0, t0 - f * 1.3f + rt * 1.1f + up * 0.2f, t0 - f * 1.0f, up, c1, mat); B.tri(t0, t0 - f * 1.3f - rt * 1.1f + up * 0.2f, t0 - f * 1.0f, up, c1, mat); B.tri(t0, t0 - f * 1.4f + up * 1.2f, t0 - f * 1.1f, rt, c2, mat);
    }
    if (ghost) for (size_t i = from; i < B.m.size(); i++) B.m[i].u = 0.42f;
}
