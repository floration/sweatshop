// gear.h - shapes: the saws, wedges, stumps, the fence, and everything that grows between the trees.
//
// All tools share the axe's convention: the cutting edge lies along x at z = 0, +z is the way it cuts, +x the side with the hands,
// y is square to the blade.
#pragma once
#include "geom.h"
#include "saw.h"

static void tubeLine(Mesh& m, const std::vector<vec3>& p, float r, int sides, u32 c) { for (size_t i = 0; i + 1 < p.size(); i++) cone(m, p[i], p[i + 1], r, r, sides, c); }
static void plate(Mesh& m, const std::vector<vec3>& a, const std::vector<vec3>& b, float h, u32 c) { // a flat strip between two lines in the xz plane, h thick each way
    for (size_t i = 0; i + 1 < a.size(); i++) {
        for (int s = -1; s <= 1; s += 2) { vec3 y = V(0, h * s, 0), n = V(0, (float)s, 0); auto P = [&](vec3 q) { return vt(q + y, n, q.x, q.z, c); }; quad(m, P(a[i]), P(a[i + 1]), P(b[i + 1]), P(b[i])); }
        for (int k = 0; k < 2; k++) { const std::vector<vec3>& l = k ? b : a; vec3 n = norm(l[i] - (k ? a[i] : b[i])), y = V(0, h, 0); quad(m, vt(l[i] - y, n, 0, 0, c), vt(l[i + 1] - y, n, 0, 0, c), vt(l[i + 1] + y, n, 0, 0, c), vt(l[i] + y, n, 0, 0, c)); }
    }
}
static void teeth(Mesh& m, float x0, float x1, float pitch, float hgt, float h, u32 c, bool gullets) { // pointed teeth along z = 0, set a little to either side
    int n = (int)((x1 - x0) / pitch); for (int i = 0; i < n; i++) { if (gullets && i % 5 == 4) continue; float x = x0 + i * pitch, y = (i & 1 ? h : -h) * 1.6f; vec3 a = V(x, y, -hgt), b = V(x + pitch * 0.9f, y, -hgt), t = V(x + pitch * 0.45f, y * 1.3f, 0); for (int s = -1; s <= 1; s += 2) { vec3 o = V(0, h * 0.5f * s, 0), n1 = V(0, (float)s, 0); tri(m, vt(a + o, n1, 0, 0, c), vt(b + o, n1, 0, 0, c), vt(t + o, n1, 0, 0, c)); } }
}
static void bowSaw(Mesh& m) {
    const float L = 0.76f; const u32 st = mcol(0.66f, 0.67f, 0.68f, M_STEEL), br = mcol(0.88f, 0.88f, 0.88f, M_STEEL), red = mcol(0.72f, 0.16f, 0.08f, M_PAINT), dk = mcol(0.12f, 0.11f, 0.11f, M_PAINT);
    std::vector<vec3> a, b; for (int i = 0; i <= 8; i++) { float x = -L * i / 8.0f; a.push_back(V(x, 0, -0.010f)); b.push_back(V(x, 0, -0.026f)); } plate(m, a, b, 0.0006f, st); teeth(m, -L, 0, 0.0115f, 0.011f, 0.0006f, br, true);
    std::vector<vec3> f = { V(0.012f, 0, -0.006f), V(0.026f, 0, -0.055f), V(0.026f, 0, -0.155f), V(0.004f, 0, -0.196f), V(-0.050f, 0, -0.216f), V(-L * 0.5f, 0, -0.226f), V(-L + 0.10f, 0, -0.214f), V(-L + 0.02f, 0, -0.165f), V(-L - 0.012f, 0, -0.080f), V(-L - 0.012f, 0, -0.006f) }; tubeLine(m, f, 0.0115f, 10, red); tubeLine(m, { V(0.026f, 0, -0.060f), V(0.026f, 0, -0.150f) }, 0.0150f, 10, dk);
    for (float x : { 0.004f, -L - 0.004f }) cone(m, V(x, -0.012f, -0.018f), V(x, 0.012f, -0.018f), 0.006f, 0.006f, 8, st);
}
static void crossSaw(Mesh& m) {
    const float L = 2.10f; const u32 st = mcol(0.60f, 0.61f, 0.62f, M_STEEL), br = mcol(0.88f, 0.88f, 0.88f, M_STEEL), wd = mcol(0.62f, 0.44f, 0.27f, M_HAFT);
    std::vector<vec3> a, b; for (int i = 0; i <= 28; i++) { float t = i / 28.0f, x = -L * t; a.push_back(V(x, 0, -0.018f)); b.push_back(V(x, 0, -0.082f - 0.060f * sinf(PI * t))); } plate(m, a, b, 0.0013f, st); teeth(m, -L + 0.02f, -0.03f, 0.021f, 0.020f, 0.0013f, br, true);
    for (float x : { -0.020f, -L + 0.020f }) { std::vector<vec3> p = { V(x, -0.165f, -0.055f), V(x, -0.05f, -0.055f), V(x, 0.05f, -0.055f), V(x, 0.165f, -0.055f) }; tubeLine(m, p, 0.0165f, 12, wd); for (float y : { -0.165f, 0.165f }) cone(m, V(x, y, -0.055f), V(x, y * 1.03f, -0.055f), 0.0165f, 0.001f, 12, wd); cone(m, V(x, -0.03f, -0.055f), V(x, 0.03f, -0.055f), 0.0195f, 0.0195f, 12, st); }
}
static void chainBody(Mesh& m) { // up is -z: the saw cuts with the lower edge of its bar
    auto box = [](vec3 p, vec3 c, vec3 h, float r) { vec3 q = p - c; q = V(tmax(fabsf(q.x) - h.x + r, 0.0f), tmax(fabsf(q.y) - h.y + r, 0.0f), tmax(fabsf(q.z) - h.z + r, 0.0f)); return len(q) - r; };
    auto part = [&](vec3 p, int k) -> float { switch (k) {
        case 0: { float d = box(p, V(0.175f, -0.012f, -0.095f), V(0.150f, 0.078f, 0.085f), 0.026f); d = smin(d, box(p, V(0.215f, -0.012f, -0.165f), V(0.090f, 0.060f, 0.045f), 0.030f), 0.03f); return d; }   // the cowl
        case 1: return box(p, V(0.180f, 0.074f, -0.075f), V(0.125f, 0.022f, 0.070f), 0.014f);                                        // sprocket cover, over the bar
        case 2: { float r = sqrtf((p.x - 0.19f) * (p.x - 0.19f) + (p.z + 0.075f) * (p.z + 0.075f)), d = tmax(r - 0.068f, fabsf(p.y + 0.092f) - 0.016f); float a = atan2f(p.z + 0.075f, p.x - 0.19f); if (r > 0.022f && r < 0.060f && fabsf(sinf(a * 6)) < 0.55f) d = tmax(d, -(p.y + 0.100f)); return d; }   // starter
        case 3: { float d = 1e9f; const vec3 q[7] = { V(0.31f, 0, -0.150f), V(0.38f, 0, -0.178f), V(0.450f, 0, -0.165f), V(0.485f, 0, -0.115f), V(0.470f, 0, -0.050f), V(0.41f, 0, -0.022f), V(0.30f, 0, -0.030f) }; for (int i = 0; i < 6; i++) d = smin(d, capsule(p, q[i], q[i + 1], i == 1 || i == 2 ? 0.0165f : 0.014f), 0.008f); return d; }   // rear handle
        case 4: { float d = 1e9f; const vec3 q[6] = { V(0.085f, -0.095f, -0.030f), V(0.080f, -0.125f, -0.100f), V(0.075f, -0.110f, -0.225f), V(0.075f, -0.030f, -0.255f), V(0.080f, 0.070f, -0.235f), V(0.085f, 0.085f, -0.120f) }; for (int i = 0; i < 5; i++) d = smin(d, capsule(p, q[i], q[i + 1], 0.0125f), 0.006f); return d; }   // front handle
        case 5: return tmax(box(p, V(0.012f - (p.z + 0.2f) * 0.25f, 0, -0.245f), V(0.008f, 0.085f, 0.060f), 0.006f), 0.0f + box(p, V(0, 0, -0.24f), V(0.2f, 0.2f, 0.2f), 0));                   // hand guard
        default: return box(p, V(0.020f, -0.030f, -0.075f), V(0.022f, 0.040f, 0.032f), 0.008f); } };                              // muffler
    auto sdf = [&](vec3 p) { float d = 1e9f; for (int k = 0; k < 7; k++) d = tmin(d, part(p, k)); return d; };
    sculpt(m, V(-0.04f, -0.155f, -0.325f), V(0.515f, 0.115f, 0.010f), 0.0048f, sdf, [&](vec3 p) { int b = 0; float d = 1e9f; for (int k = 0; k < 7; k++) { float q = part(p, k); if (q < d) { d = q; b = k; } } if (b == 0) return p.z < -0.060f ? mcol(0.82f, 0.30f, 0.05f, M_PAINT) : mcol(0.20f, 0.20f, 0.20f, M_PAINT); if (b == 1 || b == 2) return mcol(0.16f, 0.16f, 0.17f, M_PAINT); if (b == 6) return mcol(0.42f, 0.41f, 0.40f, M_STEEL); return mcol(0.09f, 0.09f, 0.09f, M_PAINT); });
}
static void chainBar(Mesh& bar, Mesh& chain, float L) {
    const u32 st = mcol(0.70f, 0.70f, 0.71f, M_STEEL), dk = mcol(0.30f, 0.30f, 0.31f, M_STEEL); const float W = L > 1 ? 0.100f : 0.085f; std::vector<vec3> a, b; auto half = [&](float x) { float q = tmax(0.0f, -L + W * 0.55f - x) / (W * 0.55f); return W * 0.5f * sqrtf(tmax(0.0f, 1 - q * q)); };
    for (int i = 0; i <= 30; i++) { float t = i / 30.0f, x = 0.06f - (L + 0.06f) * (1 - (1 - t) * (1 - t) * 0.6f - (1 - t) * 0.4f); a.push_back(V(x, 0, -W * 0.5f + half(x) - 0.006f)); b.push_back(V(x, 0, -W * 0.5f - half(x) + 0.006f)); } plate(bar, a, b, 0.0024f, st);
    // links lie in a groove round the edge; the picture slides by less than one link, so only the pitch has to match
    const float pt = 0.019f; for (int e = 0; e < 2; e++) for (float x = -L + W * 0.5f; x < 0.02f; x += pt) { float s = e ? -1.0f : 1.0f, z = -W * 0.5f + s * (W * 0.5f - 0.004f); boxMesh(chain, V(x, -0.0032f, z - 0.006f), V(x + pt * 0.72f, 0.0032f, z + 0.004f), dk); if ((int)((x + 9) / pt) % 2) { vec3 y = V(0, 0.0045f, 0); float z1 = z + s * 0.004f, z2 = z + s * 0.010f; quad(chain, vt(V(x, 0, z1) - y, V(0, 0, s), 0, 0, st), vt(V(x, 0, z1) + y, V(0, 0, s), 0, 0, st), vt(V(x + pt * 0.5f, 0, z2) + y, V(0, 0, s), 0, 0, st), vt(V(x + pt * 0.5f, 0, z2) - y, V(0, 0, s), 0, 0, st)); } }
    for (int i = 0; i < 9; i++) { float t = PI * (i + 0.5f) / 9, r = W * 0.5f; vec3 q = V(-L + r - sinf(t) * r, 0, -W * 0.5f + cosf(t) * r); boxMesh(chain, q - V(0.005f, 0.0032f, 0.005f), q + V(0.005f, 0.0032f, 0.005f), dk); }
}
static void wedgeMesh(Mesh& m) { // +x outward, tip toward the middle of the trunk
    const u32 c = mcol(0.95f, 0.42f, 0.06f, M_PAINT); const float w = 0.032f, h = 0.013f; vec3 t0 = V(-0.075f, 0, -w), t1 = V(-0.075f, 0, w), a = V(0.075f, -h, -w), b = V(0.075f, -h, w), d = V(0.075f, h, w), e = V(0.075f, h, -w); auto f = [&](vec3 p, vec3 q, vec3 r, vec3 s, vec3 n) { quad(m, vt(p, n, 0, 0, c), vt(q, n, 0, 0, c), vt(r, n, 0, 0, c), vt(s, n, 0, 0, c)); };
    f(t0, t1, d, e, V(-0.17f, 0.98f, 0)); f(t0, t1, b, a, V(-0.17f, -0.98f, 0)); f(a, b, d, e, V(1, 0, 0)); f(t0, t0, e, a, V(0, 0, -1)); f(t1, t1, d, b, V(0, 0, 1));
}
static void pileMesh(Mesh& m) { const int A = 44, K = 6; auto P = [&](int k, int i) { float t = k / (float)K, a = i * 2 * PI / A, r = t * (1 + 0.14f * sinf(a * 3 + 1) + 0.08f * sinf(a * 7)), y = 0.30f * powf(1 - t, 1.4f) - 0.02f; return vt(V(cosf(a) * r, y, sinf(a) * r), norm(V(cosf(a) * 0.45f, 1, sinf(a) * 0.45f)), 1, 1, mcol(0.74f, 0.60f, 0.40f, M_PLAIN)); }; for (int k = 0; k < K; k++) for (int i = 0; i < A; i++) quad(m, P(k, i), P(k + 1, i), P(k + 1, i + 1), P(k, i + 1)); }
static void stumpUnit(int sp, Mesh& m) { // diameter 1, height 1, cut level
    const int A = 22, K = 7; static const float ys[K] = { -0.35f, 0, 0.06f, 0.18f, 0.42f, 0.75f, 1.0f }; const float f = SPEC[sp].flare; auto P = [&](int j, int i) { float a = i * 2 * PI / A, y = ys[j], r = 0.5f * (1 + f * 2 * (0.55f + 0.3f * sinf(a * 4) + 0.15f * sinf(a * 7 + 1)) * expf(-tmax(y, 0.0f) * 3.4f)); return vt(V(cosf(a) * r, y, sinf(a) * r), V(cosf(a), 0.1f, sinf(a)), 1, 0, TreeMesh::woodCol(), y < 0.03f ? 0.5f : 1); };
    for (int j = 0; j + 1 < K; j++) for (int i = 0; i < A; i++) quad(m, P(j, i), P(j + 1, i), P(j + 1, i + 1), P(j, i + 1)); Vtx c = vt(V(0, 1, 0), V(0, 1, 0), 0, 0, TreeMesh::woodCol()); for (int i = 0; i < A; i++) { Vtx a = P(K - 1, i), b = P(K - 1, i + 1); a.n = b.n = c.n; a.uv[0] = b.uv[0] = 0.985f; tri(m, c, a, b); }
}

// ---- what grows in between. One unit tall or wide; wood and leaves are drawn in different ways, so they come apart
enum { P_SHRUB, P_BERRY, P_SEEDLING, P_HUCKLE, P_FLOWER_W, P_FLOWER_P, P_FLOWER_Y, P_TWIG, P_SHROOM, P_COUNT };
static void plantMesh(int kind, int lod, Mesh& wood, Mesh& leaf) {
    u32 r = 4001 + kind * 77; auto R = [&](float a, float b) { return rnds(r, a, b); };
    if (kind == P_SEEDLING) { // a young fir, knee high to head high
        const u32 bk = mcol(0.32f, 0.25f, 0.20f, M_PLAIN); if (!lod) cone(wood, V(0, 0, 0), V(0, 0.95f, 0), 0.016f, 0.004f, 5, bk); int wh = lod ? 5 : 9; for (int w = 0; w < wh; w++) { float t = (w + 0.4f) / wh, y = 0.08f + 0.86f * t, l = 0.40f * powf(1 - t, 0.8f) + 0.05f, a0 = R(0, 6); int per = lod ? 4 : 6; for (int k = 0; k < per; k++) { float a = a0 + k * 2 * PI / per + R(-0.2f, 0.2f); vec3 o = V(cosf(a), R(0.05f, 0.35f), sinf(a)); vec3 s = V(-sinf(a), 0, cosf(a)); card(leaf, Atlas::NEEDLE, V(0, y, 0), norm(o) * l, s * (l * 0.46f), norm(V(o.x * 0.5f, 0.9f, o.z * 0.5f)), V(0.80f, 1.0f, 0.86f) * (R(0.75f, 1.05f) * (0.75f + 0.35f * t)), 0.2f); } }
        for (int k = 0; k < 2; k++) card(leaf, Atlas::NEEDLE, V(0, 0.80f, 0), V(0, 0.24f, 0), k ? V(0.06f, 0, 0) : V(0, 0, 0.06f), V(0, 1, 0), V(0.9f, 1.1f, 0.9f), 0.3f); return;
    }
    if (kind <= P_HUCKLE) {
        const int cell = kind == P_SHRUB ? Atlas::ROUND : kind == P_BERRY ? Atlas::LEAF : Atlas::OAKL; const vec3 tint = kind == P_SHRUB ? V(0.72f, 0.92f, 0.62f) : kind == P_BERRY ? V(0.72f, 0.88f, 0.70f) : V(0.92f, 0.86f, 0.62f); const u32 bk = mcol(0.33f, 0.25f, 0.19f, M_PLAIN); int st = lod ? 6 : 12, per = lod ? 3 : 7; float wd = kind == P_HUCKLE ? 1.0f : 0.72f;
        for (int i = 0; i < st; i++) { // stems fan out from one root, leaves all along the upper two thirds
            float a = i * 2.4f + R(-0.4f, 0.4f), sp = powf(R(0.05f, 1), 0.6f) * wd * 0.62f, h = (1 - 0.45f * sp / wd) * R(0.75f, 1.0f); vec3 b = V(cosf(a) * sp, h, sinf(a) * sp), mid = V(b.x * 0.35f, h * 0.55f, b.z * 0.35f); if (!lod) { cone(wood, V(0, -0.03f, 0), mid, 0.011f, 0.007f, 4, bk); cone(wood, mid, b, 0.007f, 0.003f, 3, bk); }
            for (int k = 0; k < per; k++) { float t = lerpf(0.30f, 1.0f, (k + R(0, 1)) / per); vec3 q = t < 0.55f ? mid * (t / 0.55f) : mixv(mid, b, (t - 0.55f) / 0.45f), dr = norm(V(R(-1, 1), R(-0.1f, 1.0f), R(-1, 1)) + V(b.x, 0, b.z) * 0.8f), rt = norm(cross(dr, V(R(-1, 1), R(-1, 1), R(-1, 1)))); float z = (lod ? 0.46f : 0.30f) * R(0.75f, 1.15f); vec3 n = norm(V(q.x, 0.45f + q.y * 0.6f, q.z)); card(leaf, cell, q - dr * (z * 0.25f), dr * z, rt * (z * 0.5f), n, tint * (R(0.72f, 1.08f) * (0.62f + 0.45f * q.y)), 0.35f + 0.4f * q.y);
                if (kind == P_BERRY && !lod && k > 1) for (int c = 0; c < 3; c++) { vec3 e = q + V(R(-0.10f, 0.10f), R(-0.08f, 0.06f), R(-0.10f, 0.10f)); const u32 col = mcol(0.72f, 0.07f, 0.07f, M_PAINT); cone(wood, e + V(0, 0.011f, 0), e, 0.002f, 0.012f, 5, col); cone(wood, e, e - V(0, 0.012f, 0), 0.012f, 0.002f, 5, col); } } }
        return;
    }
    if (kind <= P_FLOWER_Y) { // a clump: thin stems, five petals each
        const u32 g = mcol(0.30f, 0.42f, 0.16f, M_PLAIN), mid = mcol(0.90f, 0.66f, 0.12f, M_PLAIN), pc = kind == P_FLOWER_W ? mcol(0.93f, 0.92f, 0.86f, M_PLAIN) : kind == P_FLOWER_P ? mcol(0.52f, 0.36f, 0.78f, M_PLAIN) : mcol(0.95f, 0.80f, 0.18f, M_PLAIN); int n = lod ? 5 : 11; for (int i = 0; i < n; i++) { float a = R(0, 6.28f), d = sqrtf(R(0, 1)) * 0.75f, h = R(0.55f, 1.0f); vec3 b = V(cosf(a) * d, 0, sinf(a) * d), t = b + V(R(-0.12f, 0.12f), h, R(-0.12f, 0.12f)), up = norm(V(R(-0.4f, 0.4f), 1, R(-0.4f, 0.4f))), x = norm(cross(up, V(0.3f, 0.1f, 1))), y = cross(up, x); if (!lod) { cone(wood, b, t, 0.012f, 0.008f, 3, g); vec3 lf = b + V(0, h * 0.35f, 0); tri(wood, vt(lf, up, 0, 0, g), vt(lf + x * 0.20f + V(0, 0.10f, 0), up, 0, 0, g), vt(lf + x * 0.10f + y * 0.06f + V(0, 0.02f, 0), up, 0, 0, g)); }
            float s = kind == P_FLOWER_P ? 0.085f : 0.11f; for (int p = 0; p < 5; p++) { float q = p * 2 * PI / 5; vec3 o = x * cosf(q) + y * sinf(q), w = y * cosf(q) - x * sinf(q); quad(wood, vt(t, up, 0, 0, pc), vt(t + o * (s * 0.6f) + w * (s * 0.38f) + up * (s * 0.18f), up, 0, 0, pc), vt(t + o * s + up * (s * 0.10f), up, 0, 0, pc), vt(t + o * (s * 0.6f) - w * (s * 0.38f) + up * (s * 0.18f), up, 0, 0, pc)); } cone(wood, t, t + up * 0.022f, 0.026f, 0.012f, 5, mid); }
        return;
    }
    if (kind == P_TWIG) { const u32 c = mcol(0.34f, 0.27f, 0.21f, M_PLAIN); vec3 p = V(-0.5f, 0.02f, 0); for (int i = 0; i < 5; i++) { vec3 q = p + V(0.2f, R(-0.008f, 0.02f), R(-0.05f, 0.05f)); cone(wood, p, q, 0.017f - i * 0.0028f, 0.0142f - i * 0.0028f, 5, c); if (i && !lod) { float s = i & 1 ? 1.0f : -1.0f; vec3 e = p + V(R(0.12f, 0.26f), R(0.0f, 0.09f), s * R(0.10f, 0.26f)); cone(wood, p, e, 0.009f, 0.003f, 4, c); } p = q; } return; }
    for (int i = 0; i < (lod ? 3 : 6); i++) { // mushrooms
        float a = R(0, 6.28f), d = R(0.1f, 0.6f), h = R(0.35f, 1.0f), rr = h * R(0.32f, 0.45f); vec3 b = V(cosf(a) * d, 0, sinf(a) * d), t = b + V(R(-0.06f, 0.06f), h, R(-0.06f, 0.06f)); const u32 s = mcol(0.80f, 0.74f, 0.62f, M_LEATHER), c = mcol(0.66f, 0.38f, 0.20f, M_LEATHER), u = mcol(0.62f, 0.52f, 0.40f, M_PLAIN); cone(wood, b, t, h * 0.085f, h * 0.06f, 7, s); const int A = 10; float py = 0, pr = rr; for (int k = 1; k <= 4; k++) { float q = k / 4.0f * PI / 2, y = sinf(q) * rr * 0.62f, r1 = cosf(q) * rr; cone(wood, t + V(0, py, 0), t + V(0, y, 0), pr, tmax(r1, 0.002f), A, c); py = y; pr = r1; } cone(wood, t + V(0, 0.02f * h, 0), t, 0.002f, rr, A, u);
    }
}
