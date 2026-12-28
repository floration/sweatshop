// sculpt.h - turns distance functions into triangles, and with that makes the man who only wants to read: his body, his clothes,
// his hands with every joint of every finger, his book, his can, his bag and his cool box. Everything is made at startup.
//
// Every part hangs on one bone and is made in that bone's own space, so nothing is ever stretched: joints are round ends inside each
// other. A vertex carries its bone in uv.x, what it is made of in the material byte, and how open it lies (occlusion) in the last
// byte of the normal. guy.vert and guy.frag draw it.
#pragma once
#include "yard.h"
#include "ui.h"

struct M34 { vec3 x, y, z, p; };      // three axes and a place
static inline vec3 turn(const M34& m, vec3 v) { return m.x * v.x + m.y * v.y + m.z * v.z; }
static inline vec3 at(const M34& m, vec3 v) { return turn(m, v) + m.p; }
static inline vec3 into(const M34& m, vec3 v) { v = v - m.p; return V(dot(v, m.x), dot(v, m.y), dot(v, m.z)); }
static inline M34 operator*(const M34& a, const M34& b) { M34 r = { turn(a, b.x), turn(a, b.y), turn(a, b.z), at(a, b.p) }; return r; }
static inline M34 mTo(vec3 p) { M34 r = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), p }; return r; }
static inline M34 rotX(float a) { float s = sinf(a), c = cosf(a); M34 r = { V(1, 0, 0), V(0, c, s), V(0, -s, c), V(0, 0, 0) }; return r; }
static inline M34 rotY(float a) { float s = sinf(a), c = cosf(a); M34 r = { V(c, 0, -s), V(0, 1, 0), V(s, 0, c), V(0, 0, 0) }; return r; }
static inline M34 rotZ(float a) { float s = sinf(a), c = cosf(a); M34 r = { V(c, s, 0), V(-s, c, 0), V(0, 0, 1), V(0, 0, 0) }; return r; }
static inline M34 about(M34 r, vec3 c) { r.p = c - turn(r, c); return r; }      // the same turn, but around c

// what the parts hang on. Left comes first; his left is +x, he faces +z
enum Bone { B_BASE, B_CHEST, B_HEAD, B_JAW, B_EYE, B_LID = B_EYE + 2, B_BROW, B_ARM = B_BROW + 2, B_FORE = B_ARM + 2, B_HAND = B_FORE + 2, B_FINGER = B_HAND + 2, B_BOOK = B_FINGER + 30, B_CAN = B_BOOK + 12, B_SODA = B_CAN + 4, B_COUNT = B_SODA + 3 };      // four books and four cans: the one he has and what lies about. Three more cans stand around the park (career.inc)
enum Stuff { G_SKIN, G_HOODIE, G_PANTS, G_KNIT, G_HAIR, G_GLOSS, G_PAGE, G_COVER, G_CAN, G_EYE, G_MATTE };

namespace guy {
// where things are on him, in meters, sitting on a seat 38 cm high
static const float SEAT_H = 0.38f, ARM1 = 0.28f, ARM2 = 0.25f, EYE_X = 0.0315f, EYE_Y = 1.193f, EYE_Z = 0.0735f, EYE_R = 0.0135f;
static const vec3 WAIST = { 0, 0.56f, 0 }, NECK = { 0, 1.02f, -0.015f }, SHOULDER = { 0.178f, 0.925f, -0.008f }, MOUTH = { 0, 1.130f, 0.100f };
static const vec3 ROOT[4] = { { 0.0300f, -0.0900f, 0 }, { 0.0100f, -0.0935f, 0 }, { -0.0100f, -0.0910f, 0 }, { -0.0290f, -0.0830f, 0 } };      // where the fingers begin on a left hand
static const float PHAL[5][3] = { { 0.042f, 0.026f, 0.020f }, { 0.046f, 0.029f, 0.021f }, { 0.043f, 0.027f, 0.021f }, { 0.034f, 0.020f, 0.018f }, { 0.040f, 0.033f, 0.025f } };
static const float THICK[5][4] = { { 0.0098f, 0.0090f, 0.0083f, 0.0072f }, { 0.0100f, 0.0093f, 0.0085f, 0.0074f }, { 0.0097f, 0.0089f, 0.0081f, 0.0071f }, { 0.0086f, 0.0078f, 0.0071f, 0.0063f }, { 0.0128f, 0.0112f, 0.0103f, 0.0086f } };
static const vec3 THUMB = { 0.0270f, -0.0230f, 0.0070f };
static const float BOOK_W = 0.112f, BOOK_H = 0.091f, BOOK_T = 0.012f, CAN_R = 0.033f, CAN_H = 0.0575f;      // a half of the book: wide, half high, thick

// ---- distances
static inline float smin(float a, float b, float k) { float h = tmax(k - fabsf(a - b), 0.0f) / k; return tmin(a, b) - h * h * k * 0.25f; }
static inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }
static inline float ell(vec3 p, vec3 r) { float a = len(V(p.x / r.x, p.y / r.y, p.z / r.z)), b = len(V(p.x / (r.x * r.x), p.y / (r.y * r.y), p.z / (r.z * r.z))); return b < 1e-6f ? -tmin(r.x, tmin(r.y, r.z)) : a * (a - 1) / b; }
static inline float cap(vec3 p, vec3 a, vec3 b, float ra, float rb) { vec3 d = b - a, q = p - a; float t = clampf(dot(q, d) / dot(d, d), 0, 1); return len(q - d * t) - lerpf(ra, rb, t); }
static inline float rbox(vec3 p, vec3 h, float r) { vec3 q = V(fabsf(p.x) - h.x + r, fabsf(p.y) - h.y + r, fabsf(p.z) - h.z + r), m = V(tmax(q.x, 0.0f), tmax(q.y, 0.0f), tmax(q.z, 0.0f)); return len(m) + tmin(tmax(q.x, tmax(q.y, q.z)), 0.0f) - r; }
static inline float bump(float x, float w) { return expf(-x * x / (w * w)); }

// ---- surface nets: one point in every cell the surface runs through, pulled onto it, and a square across every edge it cuts
static float coarse = 1;      // 3 for the copy of him that is drawn from far away
template<class F, class C> static void sculpt(Mesh& o, F f, vec3 lo, vec3 hi, float h, int bone, int mat, C color) {
    if (coarse > 1) { h *= coarse; lo = lo - V(h, h, h); hi += V(h, h, h); }
    const int nx = (int)ceilf((hi.x - lo.x) / h) + 1, ny = (int)ceilf((hi.y - lo.y) / h) + 1, nz = (int)ceilf((hi.z - lo.z) / h) + 1, B = 8; std::vector<float> v((size_t)nx * ny * nz); auto id = [&](int x, int y, int z) { return (size_t)z * nx * ny + (size_t)y * nx + x; }; auto P = [&](float x, float y, float z) { return V(lo.x + x * h, lo.y + y * h, lo.z + z * h); };
    for (int z = 0; z < nz; z += B) for (int y = 0; y < ny; y += B) for (int x = 0; x < nx; x += B) { float d = f(P(x + 3.5f, y + 3.5f, z + 3.5f)); bool far = fabsf(d) > h * 13; for (int k = z; k < tmin(z + B, nz); k++) for (int j = y; j < tmin(y + B, ny); j++) for (int i = x; i < tmin(x + B, nx); i++) v[id(i, j, k)] = far ? d : f(P((float)i, (float)j, (float)k)); }      // nowhere near: one look is enough for the whole block
    std::vector<int> cell(v.size(), -1); std::vector<Vtx> pt; const float e = h * 0.4f; auto grad = [&](vec3 p) { return V(f(p + V(e, 0, 0)) - f(p - V(e, 0, 0)), f(p + V(0, e, 0)) - f(p - V(0, e, 0)), f(p + V(0, 0, e)) - f(p - V(0, 0, e))) * (0.5f / e); };
    for (int z = 0; z + 1 < nz; z++) for (int y = 0; y + 1 < ny; y++) for (int x = 0; x + 1 < nx; x++) {
        float c[8]; int in = 0; for (int k = 0; k < 8; k++) { c[k] = v[id(x + (k & 1), y + (k >> 1 & 1), z + (k >> 2))]; in += c[k] < 0; } if (!in || in == 8) continue; vec3 s = V(0, 0, 0); int n = 0;
        for (int a = 0; a < 8; a++) for (int ax = 0; ax < 3; ax++) { int b = a | 1 << ax; if (b == a || (c[a] < 0) == (c[b] < 0)) continue; float t = c[a] / (c[a] - c[b]); vec3 q = V((float)(a & 1), (float)(a >> 1 & 1), (float)(a >> 2)); (&q.x)[ax] += t; s += q; n++; }
        vec3 p = P(x + s.x / n, y + s.y / n, z + s.z / n), g = grad(p); for (int it = 0; it < 2; it++) { float d = f(p), gg = tmax(dot(g, g), 0.2f); vec3 m = g * (-d / gg); float l = len(m); if (l > h * 0.6f) m = m * (h * 0.6f / l); p += m; } g = norm(grad(p));
        float ao = 0; for (int k = 1; k <= 4; k++) { float d = 0.007f * k * k; ao += tmax(0.0f, d - f(p + g * d)) / d * 0.25f; } Vtx q = vtx(p, V((float)bone, 0, 0), color(p, g), mat, g); q.pad = (i8)(clampf(1 - ao * 0.9f, 0.1f, 1) * 127); cell[id(x, y, z)] = (int)pt.size(); pt.push_back(q); }
    const int D[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }; for (int z = 1; z + 1 < nz; z++) for (int y = 1; y + 1 < ny; y++) for (int x = 1; x + 1 < nx; x++) for (int a = 0; a < 3; a++) {
        if ((v[id(x, y, z)] < 0) == (v[id(x + D[a][0], y + D[a][1], z + D[a][2])] < 0)) continue; const int *b = D[(a + 1) % 3], *c = D[(a + 2) % 3]; int q[4] = { cell[id(x, y, z)], cell[id(x - b[0], y - b[1], z - b[2])], cell[id(x - b[0] - c[0], y - b[1] - c[1], z - b[2] - c[2])], cell[id(x - c[0], y - c[1], z - c[2])] }; if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[3] < 0) continue; for (int k : { 0, 1, 2, 0, 2, 3 }) o.push_back(pt[q[k]]); }
}
// what the ordinary shapes of yard.h made since `from` hangs on this bone; their uv moves up one place
static void tag(Mesh& o, size_t from, int bone, int mat) { for (size_t i = from; i < o.size(); i++) { Vtx& v = o[i]; v.w = v.v; v.v = v.u; v.u = (float)bone; v.m = (u8)mat; v.pad = 127; } }
static void again(Mesh& o, size_t from, size_t to, int bone) { for (size_t i = from; i < to; i++) { Vtx v = o[i]; v.u = (float)bone; o.push_back(v); } }

static const vec3 SKIN = { 0.87f, 0.64f, 0.51f }, HOODIE = { 0.20f, 0.31f, 0.47f }, PANTS = { 0.66f, 0.57f, 0.42f }, HAIR = { 0.36f, 0.21f, 0.12f }, WOOL = { 0.86f, 0.61f, 0.17f };

// ---- the parts
static float pants(vec3 p) {
    vec3 q = V(fabsf(p.x), p.y, p.z); const float az = p.x > 0 ? 0.500f : 0.410f; vec3 hip = V(0.085f, 0.470f, 0.03f), knee = V(0.135f, 0.478f, 0.43f), ank = V(0.135f, 0.09f, az);
    float d = ell(p - V(0, 0.475f, -0.01f), V(0.168f, 0.098f, 0.132f)); d = smin(d, cap(q, hip, knee, 0.088f, 0.067f), 0.04f); d = smin(d, cap(q, knee, ank, 0.065f, 0.056f), 0.03f);
    d += 0.0030f * sinf(p.z * 92 + q.x * 34 + 2 * sinf(p.y * 38)) * bump(p.z - 0.40f, 0.075f) + 0.0028f * sinf((p.z + p.y * 0.8f) * 84 + q.x * 22) * bump(p.z - 0.07f, 0.07f) + 0.0022f * sinf(p.y * 120 + p.z * 30) * bump(p.y - 0.13f, 0.05f);
    if (p.z < 0.25f) d = smax(d, SEAT_H + 0.004f - p.y, 0.012f); return smax(d, 0.082f - p.y, 0.006f);
}
static float hoodie(vec3 p) {
    vec3 q = V(fabsf(p.x), p.y, p.z); float d = ell(p - V(0, 0.60f, 0.010f), V(0.172f, 0.150f, 0.134f)); d = smin(d, ell(p - V(0, 0.515f, -0.004f), V(0.182f, 0.115f, 0.148f)), 0.05f); d = smin(d, ell(p - V(0, 0.785f, -0.008f), V(0.172f, 0.200f, 0.120f)), 0.06f); d = smin(d, cap(q, V(0, 0.930f, -0.012f), V(0.150f, 0.922f, -0.010f), 0.070f, 0.062f), 0.05f); d = smin(d, cap(p, V(0, 0.93f, -0.02f), V(0, 1.0f, -0.016f), 0.075f, 0.060f), 0.04f);
    { vec3 h = p - V(0, 0.985f, -0.018f); h.y -= -h.z * 0.35f; float a = sqrtf(h.x * h.x + h.z * h.z * 1.05f) - 0.074f, back = smooth(0.03f, -0.08f, h.z), m = lerpf(0.022f, 0.034f, back); h.y += back * 0.018f; d = smin(d, sqrtf(a * a + h.y * h.y) - m, 0.012f); }      // the hood, lying round his neck
    d = smax(d, -cap(p, V(0, 0.99f, -0.015f), V(0, 1.2f, -0.012f), 0.056f, 0.075f), 0.018f);
    if (p.z > 0) d -= 0.005f * smooth(0.112f, 0.106f, q.x + tmax(0.0f, p.y - 0.60f) * 0.5f) * smooth(0.692f, 0.686f, p.y);      // the pocket
    d += 0.0058f * sinf(p.y * 74 + 2.8f * sinf(p.x * 13) + p.z * 14) * bump(p.y - 0.585f, 0.055f) + 0.0042f * sinf((q.x * 0.9f - p.y) * 66) * bump(q.x - 0.13f, 0.05f) * bump(p.y - 0.84f, 0.08f) + 0.0030f * sinf(p.y * 41 - q.x * 38 + p.z * 9) * bump(p.y - 0.73f, 0.07f);
    d = smin(d, smax(d - 0.0065f, fabsf(p.y - 0.478f) - 0.022f, 0.004f), 0.002f); return smax(d, 0.452f - p.y, 0.012f);      // the band round the bottom
}
static float face(vec3 p) {
    vec3 q = V(fabsf(p.x), p.y, p.z); float d = ell(p - V(0, 1.215f, 0), V(0.076f, 0.092f, 0.095f)); d = smin(d, ell(p - V(0, 1.140f, 0.026f), V(0.057f, 0.063f, 0.064f)), 0.035f); d = smin(d, ell(q - V(0.040f, 1.168f, 0.066f), V(0.022f, 0.020f, 0.018f)), 0.022f);
    d = smin(d, cap(q, V(0, 1.2165f, 0.0895f), V(0.042f, 1.2175f, 0.0745f), 0.0095f, 0.0085f), 0.012f); d = smax(d, -(len(q - V(EYE_X, EYE_Y, 0.0960f)) - 0.0185f), 0.009f);
    d = smin(d, cap(p, V(0, 1.204f, 0.0910f), V(0, 1.1665f, 0.1150f), 0.0078f, 0.0112f), 0.010f); d = smin(d, len(p - V(0, 1.1615f, 0.1155f)) - 0.0118f, 0.007f); d = smin(d, len(q - V(0.0115f, 1.1585f, 0.1045f)) - 0.0078f, 0.006f); d = smax(d, -(ell(q - V(0.0062f, 1.1500f, 0.1125f), V(0.0036f, 0.0050f, 0.0048f))), 0.003f);
    { vec3 e = q - V(0.0775f, 1.186f, -0.006f); e = V(e.x - e.z * -0.25f, e.y, e.z); float a = ell(e, V(0.0095f, 0.0310f, 0.0195f)); a = smax(a, -ell(e - V(0.0085f, 0.002f, 0.0015f), V(0.0070f, 0.0185f, 0.0105f)), 0.004f); d = smin(d, a, 0.006f); }      // ears
    d = smin(d, cap(p, V(0, 0.985f, -0.018f), V(0, 1.125f, -0.010f), 0.053f, 0.050f), 0.02f); d = smax(d, -ell(p - V(0, 1.1295f, 0.098f), V(0.0215f, 0.0085f, 0.022f)), 0.004f); return d;
}
static float beard(vec3 p) {      // it hangs on the jaw, lower lip and all
    vec3 q = V(fabsf(p.x), p.y, p.z); float d = ell(p - V(0, 1.122f, 0.026f), V(0.0665f, 0.0700f, 0.0790f)); d = smin(d, ell(p - V(0, 1.086f, 0.066f), V(0.038f, 0.028f, 0.034f)), 0.03f);
    float top = 1.1195f + 0.026f * smooth(0.020f, 0.046f, q.x) + 0.055f * smooth(0.055f, 0.010f, p.z); d = smax(d, p.y - top, 0.008f); d = smax(d, -p.z - 0.004f, 0.01f); d = smax(d, -cap(p, V(0, 0.99f, -0.018f), V(0, 1.10f, -0.012f), 0.0525f, 0.050f), 0.01f);
    float a = atan2f(p.x, p.z + 0.01f); return d + 0.0011f * sinf(a * 46 + 3 * sinf(p.y * 95)) + 0.0009f * sinf(a * 83 + p.y * 120);
}
static float beanie(vec3 p) {
    vec3 c = p - V(0, 1.246f, -0.009f); float rim = 1.2280f + (p.z - 0.09f) * 0.20f, d = ell(c, V(0.0845f, 0.088f, 0.1045f)); d = smin(d, ell(c - V(0, 0.026f, -0.022f), V(0.072f, 0.062f, 0.084f)), 0.03f); float fold = d - 0.0062f; fold = smax(fold, p.y - rim - 0.040f, 0.007f); d = smin(d, fold, 0.003f); d = smax(d, rim - p.y, 0.008f); return smax(d, -ell(c, V(0.077f, 0.081f, 0.096f)), 0.004f);
}
static float palm(vec3 p) {      // a left hand: fingers down, palm to +z, thumb to +x
    float d = cap(V(p.x, p.y, p.z * 1.32f), V(0, 0.006f, 0), V(0, -0.012f, 0), 0.0250f, 0.0265f) / 1.2f, k = 1 - 0.18f * smooth(-0.075f, -0.010f, p.y); d = smin(d, rbox(V(p.x / k, p.y + 0.051f, p.z + 0.0015f), V(0.0400f, 0.0405f, 0.0128f), 0.0118f) * k, 0.016f);
    for (int i = 0; i < 4; i++) d = smin(d, len(p - ROOT[i]) - THICK[i][0] * 1.04f, 0.007f); d = smin(d, ell(p - V(0.0215f, -0.0360f, 0.0085f), V(0.0165f, 0.0265f, 0.0125f)), 0.012f); d = smin(d, ell(p - V(-0.024f, -0.042f, 0.0065f), V(0.012f, 0.028f, 0.0100f)), 0.012f); d = smin(d, cap(p, THUMB, V(0.0330f, -0.0540f, 0.0050f), 0.0118f, 0.0085f), 0.014f);
    return smax(d, -ell(p - V(-0.001f, -0.052f, 0.0185f), V(0.017f, 0.028f, 0.0070f)), 0.012f);
}

static void lathe(Mesh& o, const float (*pr)[2], int n, const vec3* col, int bone, int mat, int seg = 40) {      // rings: radius, height
    for (int j = 0; j + 1 < n; j++) for (int i = 0; i < seg; i++) { auto P = [&](int a, int b) { float t = (i + a) * 2 * PI / seg; float dr = pr[j + 1][0] - pr[j][0], dy = pr[j + 1][1] - pr[j][1]; vec3 q = V(cosf(t), 0, sinf(t)); Vtx v = vtx(q * pr[j + b][0] + V(0, pr[j + b][1], 0), V((float)bone, (i + a) / (float)seg, pr[j + b][1]), col[j], mat, norm(q * dy + V(0, -dr, 0))); v.pad = 127; return v; }; Vtx A = P(0, 0), B = P(1, 0), C = P(1, 1), E = P(0, 1); for (Vtx& q : std::vector<Vtx>{ A, B, C, A, C, E }) o.push_back(q); }
}
static void book(Mesh& o, int b) {      // two halves and a loose page. y is up the page, z is toward the reader
    const vec3 I[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }, RED = V(0.66f, 0.15f, 0.13f), PAPER = V(0.93f, 0.90f, 0.81f), INK = V(0.97f, 0.90f, 0.72f); for (int s = 0; s < 2; s++) { const float k = s ? 1.0f : -1.0f; size_t m = o.size();
        box(o, V(k * BOOK_W / 2, 0, 0.001f), I, V(BOOK_W / 2, BOOK_H, 0.001f), RED); if (!s) box(o, V(0, 0, 0.0005f), I, V(0.0065f, BOOK_H, 0.0011f), RED); tag(o, m, b + s, G_COVER); m = o.size(); box(o, V(k * 0.055f, 0, 0.0067f), I, V(0.0535f, BOOK_H - 0.004f, 0.0047f), PAPER * 0.93f); tag(o, m, b + s, G_MATTE);
        m = o.size(); const float x0 = s ? 0.0015f : -0.1085f, x1 = s ? 0.1085f : -0.0015f, h = BOOK_H - 0.004f, z = 0.0116f; quad(o, V(x0, -h, z), V(x1, -h, z), V(x1, h, z), V(x0, h, z), V(0, 0, 1), PAPER, 0); tag(o, m, b + s, G_PAGE); }
    size_t m = o.size(); for (int i = 0; i < 6; i++) { float a = i / 6.0f, c = (i + 1) / 6.0f, h = BOOK_H - 0.0045f; auto Z = [](float t) { return 0.006f * sinf(PI * t); }; quad(o, V(a * 0.107f, -h, Z(a)), V(c * 0.107f, -h, Z(c)), V(c * 0.107f, h, Z(c)), V(a * 0.107f, h, Z(a)), V(0, 0, 1), PAPER, 0); for (size_t j = o.size() - 6; j < o.size(); j++) o[j].u = a + (c - a) * o[j].u; } tag(o, m, b + 2, G_PAGE);
    // what it is about, on the front
    m = o.size(); if (g_pf.ok) { const char* T[3] = { "HOW TO", "STAY", "CALM" }; float y = 0.062f; const float px = 0.00165f; for (const char* t : T) { int w = 0; for (const char* c = t; *c; c++) w += g_pf.adv[*c - 32]; float x = -BOOK_W / 2 + w * px / 2; for (const char* c = t; *c; c++) { for (int r = 0; r < g_pf.h; r++) for (int i = 0; i < 32; i++) if (g_pf.rows[*c - 32][r] >> i & 1) { float X = x - i * px, Y = y - (r - g_pf.top) * px, z = -0.00035f; quad(o, V(X, Y - px, z), V(X - px, Y - px, z), V(X - px, Y, z), V(X, Y, z), V(0, 0, -1), INK, 0); } x -= g_pf.adv[*c - 32] * px; } y -= 0.027f; }
        for (int i = 0; i < 2; i++) { float Y = i ? -0.078f : 0.076f; quad(o, V(-0.010f, Y, -0.00035f), V(-0.102f, Y, -0.00035f), V(-0.102f, Y + 0.002f, -0.00035f), V(-0.010f, Y + 0.002f, -0.00035f), V(0, 0, -1), INK, 0); } } tag(o, m, b, G_COVER);
}
static void can(Mesh& o, int b) {
    const float P[][2] = { { 0.000f, -0.0520f }, { 0.0200f, -0.0530f }, { 0.0245f, -0.0575f }, { 0.0262f, -0.0570f }, { 0.0330f, -0.0480f }, { 0.0330f, -0.0200f }, { 0.0330f, -0.0150f }, { 0.0330f, 0.0220f }, { 0.0330f, 0.0270f }, { 0.0330f, 0.0420f }, { 0.0272f, 0.0540f }, { 0.0275f, 0.0575f }, { 0.0258f, 0.0572f }, { 0.0250f, 0.0535f }, { 0.0f, 0.0535f } };
    const vec3 AL = V(0.80f, 0.81f, 0.82f), CR = V(0.95f, 0.91f, 0.80f), TL = V(0.10f, 0.47f, 0.46f), OR = V(0.95f, 0.52f, 0.16f), K[] = { AL, AL, AL, AL, TL, OR, CR, OR, TL, TL, AL, AL, AL, AL }; lathe(o, P, 15, K, b, G_CAN);
    size_t m = o.size(); for (int i = 0; i < 14; i++) { float a = i * 2 * PI / 14, c = (i + 1) * 2 * PI / 14; auto Q = [](float t) { return V(cosf(t) * 0.0075f, 0.0539f, 0.0125f + sinf(t) * 0.0095f); }; for (vec3 q : { V(0, 0.0539f, 0.0125f), Q(a), Q(c) }) o.push_back(vtx(q, V(0, 0, 0), V(0.05f, 0.03f, 0.03f), 0, V(0, 1, 0))); } tag(o, m, b, G_MATTE); m = o.size(); const vec3 I[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }; box(o, V(0, 0.0550f, -0.007f), I, V(0.0065f, 0.0011f, 0.0105f), AL * 0.72f); tag(o, m, b, G_CAN);
}

static void build(Mesh& o, float rough = 1) {
    coarse = rough;
    auto plain = [](vec3 c) { return [c](vec3, vec3) { return c; }; };
    // legs and shoes; nothing below the waist moves
    sculpt(o, pants, V(-0.23f, 0.05f, -0.17f), V(0.23f, 0.61f, 0.60f), 0.0068f, B_BASE, G_PANTS, plain(PANTS));
    for (int s = -1; s <= 1; s += 2) { const vec3 c = V(s * 0.135f, 0, s > 0 ? 0.500f : 0.410f); auto up = [c, s](vec3 p) { vec3 q = p - c; q.x -= s * q.z * 0.10f; float d = smin(ell(q - V(0, 0.056f, -0.010f), V(0.041f, 0.058f, 0.060f)), ell(q - V(0, 0.038f, 0.085f), V(0.0435f, 0.036f, 0.098f)), 0.035f); d = smax(d, q.y - 0.094f, 0.006f); return smax(d, 0.018f - q.y, 0.004f); };
        const vec3 lo = c + V(-0.07f, -0.01f, -0.10f), hi = c + V(0.07f, 0.12f, 0.21f); sculpt(o, up, lo, hi, 0.0042f, B_BASE, G_MATTE, plain(V(0.23f, 0.25f, 0.26f)));
        sculpt(o, [c, s](vec3 p) { vec3 q = p - c; q.x -= s * q.z * 0.10f; float t = clampf((q.z + 0.03f) / 0.165f, 0, 1), d = sqrtf(q.x * q.x + (q.z + 0.03f - 0.165f * t) * (q.z + 0.03f - 0.165f * t)) - lerpf(0.0445f, 0.0495f, t); return smax(d, fabsf(q.y - 0.0145f) - 0.0140f, 0.007f); }, lo, hi, 0.0042f, B_BASE, G_GLOSS, plain(V(0.90f, 0.88f, 0.82f)));
        sculpt(o, [c](vec3 p) { return cap(p, c + V(0, 0.07f, -0.006f), c + V(0, 0.15f, -0.004f), 0.038f, 0.040f); }, c + V(-0.06f, 0.02f, -0.06f), c + V(0.06f, 0.21f, 0.06f), 0.006f, B_BASE, G_MATTE, plain(V(0.90f, 0.89f, 0.86f)));
        size_t m = o.size(); for (int i = 0; i < 4; i++) { float z = 0.042f + i * 0.020f; auto top = [&](float x) { vec3 p = c + V(x + s * z * 0.10f, 0.14f, z); for (int k = 0; k < 40; k++) { float d = up(p); if (d < 0.0002f) break; p.y -= d * 0.8f; } return p + V(0, 0.0012f, 0); }; vec3 a = top(-0.021f), b = top(-0.007f), e = top(0.007f), f = top(0.021f); tube(o, a, b, 0.0024f, 0.0024f, V(0.93f, 0.92f, 0.88f), 3); tube(o, b, e, 0.0024f, 0.0024f, V(0.93f, 0.92f, 0.88f), 3); tube(o, e, f, 0.0024f, 0.0024f, V(0.93f, 0.92f, 0.88f), 3); } tag(o, m, B_BASE, G_MATTE); }
    // hoodie, with its strings
    sculpt(o, hoodie, V(-0.24f, 0.42f, -0.19f), V(0.24f, 1.06f, 0.19f), 0.0062f, B_CHEST, G_HOODIE, plain(HOODIE));
    { size_t m = o.size(); for (int s = -1; s <= 1; s += 2) { vec3 l = V(0, 0, 0); for (int i = 0; i <= 7; i++) { float y = 0.968f - i * (s > 0 ? 0.0195f : 0.0225f); vec3 p = V(s * (0.030f + 0.003f * sinf(i * 0.9f)), y, 0.25f); for (int k = 0; k < 60; k++) { float d = hoodie(p); if (d < 0.0025f) break; p.z -= d * 0.7f; } if (i) tube(o, l, p, i == 7 ? 0.0038f : 0.0027f, i == 7 ? 0.0038f : 0.0027f, i == 7 ? V(0.55f, 0.55f, 0.55f) : V(0.90f, 0.87f, 0.78f), 3); l = p; } } tag(o, m, B_CHEST, G_MATTE); }
    for (int s = 0; s < 2; s++) {
        sculpt(o, [](vec3 p) { return cap(p, V(0, 0, 0), V(0, -ARM1, 0), 0.0600f, 0.0500f) + 0.0040f * sinf(p.y * 98 + p.x * 40 + 1.4f * sinf(p.z * 40)) * bump(p.y + ARM1 - 0.04f, 0.060f) + 0.0030f * sinf(p.y * 60 + p.z * 50) * bump(p.y + 0.10f, 0.07f); }, V(-0.075f, -0.36f, -0.075f), V(0.075f, 0.08f, 0.075f), 0.0062f, B_ARM + s, G_HOODIE, plain(HOODIE));
        sculpt(o, [](vec3 p) { return cap(p, V(0, -0.17f, 0), V(0, -0.247f, 0), 0.0225f, 0.0205f); }, V(-0.03f, -0.28f, -0.03f), V(0.03f, -0.14f, 0.03f), 0.004f, B_FORE + s, G_SKIN, plain(SKIN));      // the wrist, up into the sleeve
        sculpt(o, [](vec3 p) { float d = cap(p, V(0, 0, 0), V(0, -0.200f, 0), 0.0500f, 0.0400f) + 0.0040f * sinf(p.y * 112 + p.z * 36 + 1.5f * sinf(p.x * 45)) * bump(p.y + 0.160f, 0.050f) + 0.0034f * sinf(p.y * 95 + p.x * 40) * bump(p.y + 0.02f, 0.055f), c = smax(sqrtf(p.x * p.x + p.z * p.z) - 0.0385f, fabsf(p.y + 0.2240f) - 0.0200f, 0.008f); d = smin(smax(d, -0.210f - p.y, 0.010f), c, 0.005f); return smax(d, -cap(p, V(0, -0.236f, 0), V(0, -0.32f, 0), 0.0285f, 0.0290f), 0.005f); }, V(-0.065f, -0.265f, -0.065f), V(0.065f, 0.065f, 0.065f), 0.0040f, B_FORE + s, G_HOODIE, [](vec3 p, vec3) { return HOODIE * (p.y < -0.205f ? 0.86f : 1.0f); });
        const float k = s ? -1.0f : 1.0f; sculpt(o, [k](vec3 p) { return palm(V(p.x * k, p.y, p.z)); }, V(-0.06f, -0.12f, -0.035f), V(0.06f, 0.062f, 0.035f), 0.0024f, B_HAND + s, G_SKIN, [](vec3 p, vec3 n) { return mix(SKIN, V(0.90f, 0.58f, 0.47f), smooth(0.2f, 0.9f, n.z) * 0.28f + bump(p.y + 0.09f, 0.012f) * smooth(0, -0.8f, n.z) * 0.35f); });
    }
    for (int f = 0; f < 5; f++) for (int j = 0; j < 3; j++) { const float L = PHAL[f][j], a = THICK[f][j], b = THICK[f][j + 1]; const bool tip = j == 2; size_t m = o.size();
        sculpt(o, [=](vec3 p) { float d = cap(p, V(0, 0, 0), V(0, -L, 0), a, b); if (tip) { d = smin(d, ell(p - V(0, -L * 0.62f, b * 0.30f), V(b * 0.98f, L * 0.55f, b * 0.85f)), 0.004f); d = smin(d, ell(V(p.x, p.y + L * 0.86f, p.z + b * 0.70f), V(b * 0.70f, L * 0.36f, b * 0.36f)), 0.0012f); } else d = smin(d, ell(p - V(0, -L * 0.5f, b * 0.25f), V(b * 0.92f, L * 0.42f, b * 0.95f)), 0.004f); return d; }, V(-0.016f, -L - 0.014f, -0.016f), V(0.016f, 0.016f, 0.017f), 0.0019f, B_FINGER + f * 3 + j, G_SKIN,
            [=](vec3 p, vec3 n) { vec3 c = mix(SKIN, V(0.91f, 0.56f, 0.46f), tip ? 0.45f * smooth(0, -L, p.y) : 0.3f * bump(p.y, 0.007f)); if (tip && n.z < 0) { float x = p.x / (b * 0.66f), y = (p.y + L * 0.86f) / (L * 0.33f), r = sqrtf(x * x + y * y); c = mix(c, y < -0.72f ? V(0.96f, 0.86f, 0.78f) : V(0.95f, 0.72f, 0.64f), smooth(1.08f, 0.90f, r)); } return c; }); size_t e = o.size(); again(o, m, e, B_FINGER + 15 + f * 3 + j); }
    // the head
    sculpt(o, face, V(-0.105f, 0.94f, -0.115f), V(0.105f, 1.32f, 0.145f), 0.0028f, B_HEAD, G_SKIN, [](vec3 p, vec3) { vec3 q = V(fabsf(p.x), p.y, p.z), c = SKIN; if (ell(p - V(0, 1.1295f, 0.095f), V(0.021f, 0.0082f, 0.024f)) < 0.0006f) return V(0.12f, 0.03f, 0.03f); c = mix(c, V(0.90f, 0.47f, 0.40f), 0.55f * bump(len(p - V(0, 1.160f, 0.120f)), 0.018f) + 0.38f * bump(len(q - V(0.044f, 1.166f, 0.076f)), 0.022f) + (q.x > 0.074f ? 0.35f : 0)); return mix(c, V(0.70f, 0.45f, 0.38f), 0.45f * bump(len(q - V(EYE_X, EYE_Y - 0.010f, 0.086f)), 0.012f)); });
    sculpt(o, beard, V(-0.09f, 1.03f, -0.02f), V(0.09f, 1.20f, 0.125f), 0.0026f, B_JAW, G_HAIR, plain(HAIR));
    sculpt(o, [](vec3 p) { float x = fabsf(p.x); return cap(V(x, p.y, p.z), V(0, 1.1190f, 0.1005f), V(0.017f, 1.1205f, 0.0925f), 0.0060f, 0.0038f); }, V(-0.03f, 1.10f, 0.08f), V(0.03f, 1.135f, 0.115f), 0.0016f, B_JAW, G_SKIN, plain(V(0.78f, 0.42f, 0.37f)));
    sculpt(o, [](vec3 p) { vec3 q = V(fabsf(p.x), p.y, p.z); float d = tmin(cap(q, V(0.002f, 1.1425f, 0.1055f), V(0.022f, 1.1370f, 0.0985f), 0.0082f, 0.0076f), cap(q, V(0.022f, 1.1370f, 0.0985f), V(0.039f, 1.1230f, 0.0820f), 0.0076f, 0.0052f)); return d + 0.0009f * sinf(q.x * 900 + p.y * 500); }, V(-0.055f, 1.105f, 0.065f), V(0.055f, 1.16f, 0.122f), 0.0019f, B_HEAD, G_HAIR, plain(HAIR * 0.92f));
    sculpt(o, beanie, V(-0.105f, 1.17f, -0.135f), V(0.105f, 1.36f, 0.115f), 0.0036f, B_HEAD, G_KNIT, plain(WOOL));
    { auto back = [](vec3 p) { float d = ell(p - V(0, 1.205f, -0.006f), V(0.0785f, 0.085f, 0.0985f)); d = smax(d, p.z - 0.012f - 0.02f * smooth(1.17f, 1.20f, p.y), 0.006f); d = smax(d, 1.150f + 0.030f * smooth(-0.03f, 0.02f, p.z) - p.y, 0.008f); d = smax(d, -(len(V(p.x > 0 ? p.x - 0.082f : p.x + 0.082f, (p.y - 1.184f) * 0.62f, p.z + 0.006f)) - 0.0225f), 0.004f); return d + 0.0009f * sinf(atan2f(p.x, p.z) * 60 + p.y * 40); }; sculpt(o, back, V(-0.095f, 1.13f, -0.12f), V(0.095f, 1.25f, 0.045f), 0.003f, B_HEAD, G_HAIR, plain(HAIR)); }      // hair under the hat
    for (int s = 0; s < 2; s++) { const float k = s ? -1.0f : 1.0f; size_t m = o.size(); sphere(o, [](vec3 d) { return V(d.x, d.z, d.y) * EYE_R; }, [](vec3 d) { return V(d.x, d.z, d.y); }, V(0.93f, 0.91f, 0.88f), 0, 36, 24); tag(o, m, B_EYE + s, G_EYE);
        sculpt(o, [](vec3 p) { return smax(len(p) - 0.0153f, -p.y, 0.0012f); }, V(-0.018f, -0.004f, -0.018f), V(0.018f, 0.018f, 0.018f), 0.0011f, B_LID, G_SKIN, plain(SKIN * 0.95f)); for (size_t i = m; i < o.size(); i++) if ((int)o[i].u == B_LID && fabsf(o[i].x) < 0.019f) o[i].x += k * EYE_X;
        m = o.size(); sculpt(o, [](vec3 p) { return smax(len(p) - 0.0150f, p.y + p.z * 0.42f, 0.0012f); }, V(-0.018f, -0.018f, -0.018f), V(0.018f, 0.012f, 0.018f), 0.0011f, B_HEAD, G_SKIN, plain(V(0.84f, 0.58f, 0.48f))); for (size_t i = m; i < o.size(); i++) { o[i].x += k * EYE_X; o[i].y += EYE_Y; o[i].z += EYE_Z; }
        sculpt(o, [k](vec3 p) { float x = p.x * k; return tmin(cap(V(x, p.y, p.z), V(-0.014f, -0.0010f, 0.0035f), V(0.004f, 0.0022f, 0), 0.0036f, 0.0040f), cap(V(x, p.y, p.z), V(0.004f, 0.0022f, 0), V(0.0165f, -0.0014f, -0.0085f), 0.0040f, 0.0022f)) + 0.0005f * sinf(x * 1500 + p.y * 700); }, V(-0.025f, -0.01f, -0.018f), V(0.025f, 0.01f, 0.012f), 0.0013f, B_BROW + s, G_HAIR, plain(HAIR * 0.85f));
        // glasses: a ring round each eye, the bridge, an arm back to the ear
        m = o.size(); const vec3 blk = V(0.06f, 0.06f, 0.07f); auto R = [&](float t) { float c = cosf(t), q = sinf(t); return V(k * EYE_X + c * 0.0215f, EYE_Y - 0.001f + q * 0.0200f, 0.1010f - fabsf(k * EYE_X + c * 0.0215f) * 0.13f - q * 0.001f); }; for (int i = 0; i < 32; i++) tube(o, R(i * 2 * PI / 32), R((i + 1) * 2 * PI / 32), 0.0016f, 0.0016f, blk, 2); { vec3 a = R(s ? PI : 0); const vec3 h = V(k * 0.0695f, a.y + 0.003f, 0.086f); tube(o, a, h, 0.0017f, 0.0017f, blk, 2); tube(o, h, V(k * 0.0795f, 1.2040f, 0.004f), 0.0016f, 0.0016f, blk, 2); } if (!s) { tube(o, V(-0.0105f, EYE_Y + 0.004f, 0.0995f), V(0, EYE_Y + 0.0075f, 0.1035f), 0.0016f, 0.0016f, blk, 2); tube(o, V(0.0105f, EYE_Y + 0.004f, 0.0995f), V(0, EYE_Y + 0.0075f, 0.1035f), 0.0016f, 0.0016f, blk, 2); } tag(o, m, B_HEAD, G_GLOSS); }
    for (int i = 0; i < 4; i++) { book(o, B_BOOK + i * 3); can(o, B_CAN + i); } for (int i = 0; i < 3; i++) can(o, B_SODA + i);
    // a bag full of books on his left, a cool box on his right
    { const vec3 c = V(0.52f, SEAT_H + 0.155f, -0.02f); sculpt(o, [c](vec3 p) { vec3 q = p - c; float k = 1 - 0.10f * smooth(-0.1f, 0.15f, q.y); q.x /= k; float d = rbox(q, V(0.135f, 0.153f, 0.088f), 0.035f) + 0.003f * sinf(q.x * 45 + q.y * 30) * sinf(q.y * 38); d = smin(d, rbox(q - V(0, -0.045f, 0.088f), V(0.092f, 0.070f, 0.020f), 0.016f), 0.006f); return smax(d, -rbox(q - V(0, 0.12f, 0), V(0.115f, 0.13f, 0.068f), 0.03f), 0.006f); }, c - V(0.17f, 0.17f, 0.12f), c + V(0.17f, 0.17f, 0.13f), 0.0062f, B_BASE, G_PANTS, plain(V(0.34f, 0.37f, 0.27f)));
        size_t m = o.size(); const vec3 I[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }, K[4] = { V(0.66f, 0.15f, 0.13f), V(0.18f, 0.34f, 0.52f), V(0.84f, 0.70f, 0.34f), V(0.24f, 0.44f, 0.30f) }; for (int i = 0; i < 4; i++) { M34 r = rotZ(-0.10f + 0.06f * i); vec3 ax[3] = { r.x, r.y, r.z }, q = c + V(-0.066f + i * 0.040f, 0.055f + 0.012f * (i & 1), -0.004f); box(o, q, ax, V(0.0135f, 0.088f, 0.055f), K[i]); box(o, q + V(0, 0.0015f, 0.0015f), ax, V(0.0110f, 0.088f, 0.055f), V(0.92f, 0.89f, 0.80f)); } tag(o, m, B_BASE, G_MATTE);
        for (int s = -1; s <= 1; s += 2) sculpt(o, [=](vec3 p) { return cap(p, c + V(s * 0.05f, 0.135f, -0.09f), c + V(s * 0.055f, -0.10f, -0.105f), 0.009f, 0.009f); }, c + V(s * 0.05f - 0.02f, -0.13f, -0.13f), c + V(s * 0.05f + 0.02f, 0.16f, -0.07f), 0.005f, B_BASE, G_PANTS, plain(V(0.26f, 0.28f, 0.21f)));
        const vec3 b = V(-0.53f, SEAT_H + 0.115f, -0.02f); sculpt(o, [b](vec3 p) { vec3 q = p - b; float d = rbox(q, V(0.165f, 0.113f, 0.115f), 0.022f); return smax(d, -rbox(q - V(0, 0.09f, 0), V(0.143f, 0.15f, 0.093f), 0.016f), 0.005f); }, b - V(0.19f, 0.14f, 0.14f), b + V(0.19f, 0.14f, 0.14f), 0.006f, B_BASE, G_GLOSS, [b](vec3 p, vec3) { return p.y > b.y + 0.055f || (p.y > b.y - 0.10f && fabsf(p.x - b.x) < 0.150f && fabsf(p.z - b.z) < 0.100f) ? V(0.93f, 0.92f, 0.88f) : V(0.80f, 0.27f, 0.17f); });
        m = o.size(); u32 r = 5; for (int i = 0; i < 46; i++) { M34 t = rotX(rnd01(r) * 6) * rotY(rnd01(r) * 6); vec3 ax[3] = { t.x, t.y, t.z }; float s = 0.013f + 0.007f * rnd01(r); box(o, b + V((rnd01(r) * 2 - 1) * 0.122f, 0.035f + 0.020f * rnd01(r), (rnd01(r) * 2 - 1) * 0.074f), ax, V(s, s, s), V(0.80f, 0.90f, 0.95f)); } box(o, b + V(0, 0.020f, 0), I, V(0.142f, 0.012f, 0.092f), V(0.45f, 0.58f, 0.64f)); tag(o, m, B_BASE, G_GLOSS); }
}
}      // namespace guy
