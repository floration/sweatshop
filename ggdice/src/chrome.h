// chrome.h - the liquid chrome theme, year 2000: poured metal runs around the dice, neon tubes light it from the side.
// Everything metal goes through mirror(): a surface normal picks its color out of a painted studio, pink on the left, cyan on the right.
#pragma once
#include "grim.h"

namespace cr {
using namespace alch;

static u32 pack(vec3 c) { return (u32)(sat(c.x) * 255 + .5f) << 16 | (u32)(sat(c.y) * 255 + .5f) << 8 | (u32)(sat(c.z) * 255 + .5f); }
static u32 deep() { return luma(PAPER) < .5f ? mixc(PAPER, 0, .45f) : mixc(PAPER, 0xFFFFFF, .55f); }   // the glass that controls are sunk into
static u32 across(float t) { return mixc(RED, OCHRE, t); }   // neon from left to right

// n: x right, y up, z to the viewer. satin: only the bright half, so letters can stand on it
static vec3 mirror(vec3 n, float ph, bool satin = false) {
    float rx = 2 * n.z * n.x, ry = 2 * n.z * n.y, e = ry + .15f * sinf(rx * 2.6f + ph) + .06f * sinf(rx * 6.3f - ph * 1.3f + ry * 2); if (satin) e = .48f + e * .42f;
    static const float X[9] = { -1.2f, -.60f, -.16f, -.03f, .03f, .24f, .60f, .86f, 1.2f }, Y[9] = { .62f, .34f, .05f, .10f, 1.f, .86f, .36f, .62f, .95f }; float t = Y[8]; for (int i = 0; i < 8; i++) if (e < X[i + 1]) { float u = smooth01((e - X[i]) / (X[i + 1] - X[i])); t = lerpf(Y[i], Y[i + 1], u); break; } if (satin) t = luma(PAPER) > .5f ? .02f + .26f * t : .62f + .38f * t;   // light letters on dark metal where the page is light
    vec3 lo = hexc(mixc(NIGHT, 0, .35f)), hi = hexc(mixc(STARC, 0xFFFFFF, .35f)), c = mix(lo, hi, t); float k = satin ? .35f : .95f; c = c + hexc(RED) * (smooth01((-rx - .30f) / .6f) * (.25f + .6f * t) * k) + hexc(OCHRE) * (smooth01((rx - .30f) / .6f) * (.25f + .6f * t) * k);
    float s = std::max(0.f, n.x * -.36f + n.y * .62f + n.z * .70f); s = powf(s, 70); return c + vec3(1) * s;
}
// a flat shape turned into poured metal: D below zero is inside, R is how far in the edge curves
template <class F> static void metal(UI& c, float x0, float y0, float x1, float y1, float R, bool satin, float ph, F D) {
    auto H = [&](float x, float y) { float s = sat(-D(x, y) / R); return sqrtf(std::max(0.f, 1 - (1 - s) * (1 - s))) * R; };
    for (int y = std::max(0, (int)floorf(y0) - 1); y <= std::min(c.h - 1, (int)ceilf(y1) + 1); y++) for (int x = std::max(0, (int)floorf(x0) - 1); x <= std::min(c.w - 1, (int)ceilf(x1) + 1); x++) { float u = x + .5f, v = y + .5f, d = D(u, v); if (d > .5f) continue; vec3 s(0); for (int k = 0; k < 4; k++) { float a = u + (k & 1 ? .25f : -.25f), b = v + (k & 2 ? .25f : -.25f); vec3 m = mirror(norm(vec3(H(a - .7f, b) - H(a + .7f, b), H(a, b + .7f) - H(a, b - .7f), 1.4f)), ph, satin); s = s + vec3(sat(m.x), sat(m.y), sat(m.z)) * .25f; } c.dot(x, y, pack(s), sat(.5f - d)); }
}
template <class F> static void halo(UI& c, float x0, float y0, float x1, float y1, float w, u32 col, float a, F D) {   // light around a shape
    float m = w * 3; for (int y = std::max(0, (int)(y0 - m)); y <= std::min(c.h - 1, (int)(y1 + m)); y++) for (int x = std::max(0, (int)(x0 - m)); x <= std::min(c.w - 1, (int)(x1 + m)); x++) { float d = D(x + .5f, y + .5f); if (d < m) c.dot(x, y, col, a * expf(-std::max(d, 0.f) / w * 1.4f)); }
}
template <class F> static void tube(UI& c, float x0, float y0, float x1, float y1, float w, u32 col, F D) {   // a neon tube along the edge of a shape
    halo(c, x0, y0, x1, y1, w * 2.2f, col, .5f, [&](float x, float y) { return fabsf(D(x, y)); }); c.shape(x0 - w, y0 - w, x1 + w, y1 + w, col, 1, [&](float x, float y) { return fabsf(D(x, y)) - w * .5f; }); c.shape(x0 - w, y0 - w, x1 + w, y1 + w, mixc(col, 0xFFFFFF, .75f), .9f, [&](float x, float y) { return fabsf(D(x, y)) - w * .14f; });
}
static void sparkle(UI& c, float x, float y, float r, u32 col) {   // the four-pointed glint
    auto D = [=](float a, float b) { float u = fabsf(a - x) / r + 1e-4f, v = fabsf(b - y) / r + 1e-4f; return (sqrtf(u) + sqrtf(v) - 1) * r * .5f; }; halo(c, x - r * .4f, y - r * .4f, x + r * .4f, y + r * .4f, r * .35f, col, .35f, [=](float a, float b) { return len2(a - x, b - y) - r * .2f; }); c.shape(x - r, y - r, x + r, y + r, mixc(col, 0xFFFFFF, .45f), 1, D);
}

// ---- controls ----
static float pebble(float x, float y, float cx, float cy, float r) { float u = fabsf(x - cx), v = fabsf(y - cy); return powf(u * u * u + v * v * v, 1 / 3.f) - r; }
static void orb(float x, float y, float r, bool on, bool hot, bool usable) {
    auto D = [=](float a, float b) { return pebble(a, b, x, y, r); }; if (hot || on) halo(ui, x - r, y - r, x + r, y + r, 4.5f, hot ? RED : OCHRE, .55f, D); if (on) { metal(ui, x - r - 1, y - r - 1, x + r + 1, y + r + 1, r * .5f, true, .4f, [=](float a, float b) { return D(a, b) - 1; }); return; }
    ui.shape(x - r, y - r, x + r, y + r, deep(), 1, D); ui.shape(x - r, y - r, x + r, y + r, INK, usable ? .10f : .04f, [=](float a, float b) { return std::max(D(a, b) + 3, b - y + r * .1f + (a - x) * (a - x) / r * .25f); });
    if (usable) metal(ui, x - r - 2, y - r - 2, x + r + 2, y + r + 2, 1.7f, false, 1, [=](float a, float b) { return fabsf(D(a, b)) - 1.7f; }); else ui.shape(x - r, y - r, x + r, y + r, FAINT, 1, [=](float a, float b) { return fabsf(D(a, b)) - .6f; });
}
static void gauge(float x, float y, float f, float z, float mid, bool hot) {   // a neon ring that fills up around a dark lens
    const float R = 21.5f; ui.ring(x, y, R, 4.2f, deep()); ui.ring(x, y, R, 1, FAINT); float lo = std::min(f, z), hi = std::max(f, z);
    if (hi - lo > .004f) for (int j = (int)y - 28; j <= (int)y + 28; j++) for (int i = (int)x - 28; i <= (int)x + 28; i++) { float u = i + .5f - x, v = j + .5f - y, l = len2(u, v), t = fractf(atan2f(u, -v) / (2 * PI) + 1), off = t < lo ? lo - t : t > hi ? t - hi : 0; off = std::min(off, std::min(fabsf(t - hi + 1), fabsf(lo + 1 - t))); if (t >= lo && t <= hi) off = 0; float d = len2(l - R, off * 2 * PI * R); if (d > 8) continue; u32 c = across(t); ui.dot(i, j, c, .5f * expf(-std::max(0.f, d - 1.5f) / 2.4f)); ui.dot(i, j, c, sat(2.2f - d)); ui.dot(i, j, 0xFFFFFF, .75f * sat(1.1f - d)); }
    ui.disc(x, y, mid, deep()); metal(ui, x - mid - 1, y - mid - 1, x + mid + 1, y + mid + 1, 1.6f, false, 2, [=](float a, float b) { return fabsf(len2(a - x, b - y) - mid) - 1.6f; }); if (hot) halo(ui, x - mid, y - mid, x + mid, y + mid, 2, RED, .6f, [=](float a, float b) { return fabsf(len2(a - x, b - y) - mid - 2); });
    float a = f * 2 * PI, bx = x + sinf(a) * R, by = y - cosf(a) * R; metal(ui, bx - 4, by - 4, bx + 4, by + 4, 4, false, 0, [=](float p, float q) { return len2(p - bx, q - by) - 3.8f; });
}
static void slider(float x, float y, bool on, bool hot) {   // a bead of mercury in a tube, the tube lights up
    auto D = [=](float a, float b) { return segDist(a, b, x - 11, y, x + 11, y) - 9.5f; }; if (on) { halo(ui, x - 21, y - 10, x + 21, y + 10, 4, OCHRE, .5f, D); for (int j = (int)y - 11; j <= (int)y + 11; j++) for (int i = (int)x - 22; i <= (int)x + 22; i++) { float d = D(i + .5f, j + .5f); if (d < .5f) ui.dot(i, j, mixc(across((i - x + 21) / 42), 0xFFFFFF, .35f * sat(1 - fabsf(j + .5f - y) / 5)), sat(.5f - d)); } } else ui.shape(x - 21, y - 10, x + 21, y + 10, deep(), 1, D);
    metal(ui, x - 23, y - 12, x + 23, y + 12, 1.6f, false, 1.5f, [=](float a, float b) { return fabsf(D(a, b) - .6f) - 1.5f; }); if (hot) halo(ui, x - 21, y - 10, x + 21, y + 10, 2.2f, RED, .7f, [=](float a, float b) { return fabsf(D(a, b) - 3); }); float bx = x + (on ? 10.5f : -10.5f); metal(ui, bx - 8, y - 8, bx + 8, y + 8, 7.6f, false, .3f, [=](float a, float b) { return len2(a - bx, b - y) - 7.6f; });
}
static void bubble(float x, float y, u32 c, bool hot) {   // a bubble of colored gel
    const float r = 16.5f; auto D = [=](float a, float b) { return len2(a - x, b - y) - r; }; halo(ui, x - r, y - r, x + r, y + r, 4.5f, hot ? RED : c, hot ? .7f : .35f, D);
    for (int j = (int)(y - r - 1); j <= (int)(y + r + 1); j++) for (int i = (int)(x - r - 1); i <= (int)(x + r + 1); i++) { float u = (i + .5f - x) / r, v = (j + .5f - y) / r, d = D(i + .5f, j + .5f); if (d > .5f) continue; float q = u * u + v * v, low = sat(v * .8f + .1f); u32 k = mixc(mixc(c, 0, .30f * q), 0xFFFFFF, .30f * low * (1 - q * .6f)); float g = len2(u / .68f, (v + .52f) / .34f); k = mixc(k, 0xFFFFFF, .75f * sat((1 - g) * 4) * sat(.65f - v * .7f)); ui.dot(i, j, k, sat(.5f - d)); }
    metal(ui, x - r - 3, y - r - 3, x + r + 3, y + r + 3, 1.7f, false, .8f, [=](float a, float b) { return fabsf(D(a, b) - 1.2f) - 1.7f; });
}
static void plate(UI& c, float x, float y, float w, float h, float r, float al) {   // letters stand on it
    if (al < .99f) { c.shape(x, y, x + w, y + h, INK, al, [=](float a, float b) { return ticket(a, b, x + w / 2, y + h / 2, w / 2, h / 2, r); }); return; } metal(c, x, y, x + w, y + h, std::min(h * .5f, 11.f), true, .6f, [=](float a, float b) { return ticket(a, b, x + w / 2, y + h / 2, w / 2, h / 2, r); });
}
static void rim(UI& c, float x, float y, float w, float h, float r) { metal(c, x - 2, y - 2, x + w + 2, y + h + 2, 2, false, 1.2f, [=](float a, float b) { return fabsf(ticket(a, b, x + w / 2, y + h / 2, w / 2, h / 2, r)) - 2; }); }
static void edge(UI& c, float x, float y, float w, float h, float r, u32 col) {   // around buttons and cells: a hairline, neon under the mouse
    auto D = [=](float a, float b) { return ticket(a, b, x + w / 2, y + h / 2, w / 2, h / 2, r); }; if (col == RED) { tube(c, x + 1, y + 1, x + w - 1, y + h - 1, 1.8f, RED, [=](float a, float b) { return D(a, b) + 1; }); return; } c.shape(x, y, x + w, y + h, INK, .62f, [=](float a, float b) { return fabsf(D(a, b) + .7f) - .55f; });
}
static void rule(float x0, float x1, float y) { float l = fabsf(x1 - x0), d = x1 > x0 ? 1.f : -1.f; for (int i = 0; i < (int)l; i++) { float t = i / l, x = x0 + d * i; u32 c = d > 0 ? mixc(RED, INK, t) : mixc(OCHRE, INK, t); ui.dot((int)x, (int)y, c, .15f + .85f * t); ui.dot((int)x, (int)y - 1, c, .28f * t); ui.dot((int)x, (int)y + 1, c, .28f * t); } if (l > 14) sparkle(ui, x1, y + .5f, 6, INK); }
static void led(int x, int y, bool on, bool dark) { u32 c = on ? (dark ? RED : OCHRE) : dark ? mixc(LIGHT, INK, .4f) : FAINT; if (on) { halo(ui, x - 2.f, y - 2.f, x + 2.f, y + 2.f, 2.4f, c, .6f, [=](float a, float b) { return len2(a - x, b - y) - 2; }); ui.disc((float)x, (float)y, 3, c); ui.disc((float)x, (float)y, 1.3f, 0xFFFFFF, .8f); } else ui.ring((float)x, (float)y, 2.8f, 1.2f, c); }
static void wings(float x0, float x1, float y) {   // blades of metal behind the result
    for (int s = 0; s < 2; s++) { float e = s ? x1 - 10 : x0 + 10, k = s ? 1.f : -1.f; u32 col = s ? OCHRE : RED; for (int i = 0; i < 3; i++) { float dy = (i - 1) * 10.f, l = i == 1 ? 74.f : 50.f; auto D = [=](float a, float b) { float t = sat((a - e) * k / l), m = y + dy * (1 + t * .9f); return std::max(fabsf(b - m) - 5.5f * (1 - t) - .1f, std::max(-(a - e) * k, (a - e) * k - l)); }; float a0 = std::min(e, e + k * l), a1 = std::max(e, e + k * l); halo(ui, a0, y + dy - 14, a1, y + dy + 14, 3, col, .4f, D); metal(ui, a0, y + dy - 16, a1, y + dy + 16, 5, false, 1.f + i, D); } }
}
static const char* icon(const char* i) {
    static const char *SET = "L 34 10 62 24 62 56 34 70 6 56 6 24 34 10 L 6 24 34 39 62 24 L 34 39 34 70 O 74 74 20 D 74 74 6", *DROP = "B 50 4 60 28 84 44 84 66 B 84 66 84 86 68 96 50 96 B 50 96 32 96 16 86 16 66 B 16 66 16 44 40 28 50 4 B 30 64 30 76 38 84 48 84", *BACK = "B 22 26 40 6 74 8 88 34 B 88 34 100 62 82 92 50 92 B 50 92 30 92 14 78 10 60 P 8 8 14 42 44 30 L 50 30 50 54 68 64", *BARS = "T 16 90 16 62 12 T 39 90 39 40 12 T 62 90 62 54 12 T 85 90 85 14 12", *DISC = "O 50 50 45 O 50 50 15 D 50 50 6 B 24 30 32 18 40 15 50 14 B 76 70 68 82 60 85 50 86",
        *BODY = "O 50 50 34 B 24 72 -2 92 -4 100 30 78 L 24 72 24 72 B 8 80 24 92 100 34 92 20 B 92 20 88 14 78 20 74 26", *ATOM = "D 50 50 9 B 6 50 6 26 94 26 94 50 B 94 50 94 74 6 74 6 50 B 50 4 26 4 26 96 50 96 B 50 96 74 96 74 4 50 4", *DIGIT = "L 10 26 22 14 22 88 L 8 88 36 88 B 52 30 52 8 92 8 92 32 B 92 32 92 52 56 66 50 88 L 50 88 94 88", *SPARK = "P 50 2 58 42 98 50 58 58 50 98 42 58 2 50 42 42 #D 84 16 7 #D 16 84 5", *LENS = "L 6 26 30 26 38 12 62 12 70 26 94 26 94 86 6 86 6 26 O 50 55 20 #D 50 55 9";
    return i == I_TABLE ? SET : i == I_FLASK ? DROP : i == I_GLASS ? BACK : i == I_EYE ? BARS : i == I_BOOK ? DISC : i == I_SALT ? BODY : i == I_MERCURY ? ATOM : i == I_SULPHUR ? DIGIT : i == I_KEY ? SPARK : i == I_PICTURE ? LENS : i;
}

// ---- figures ----
static void cast(UI& c, const Relief& r, int x0, int y0, float ph) {   // prints a solid in chrome, neon parts shine
    const int w = r.w / r.ss, h = r.h / r.ss, k = r.ss * r.ss; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { vec3 s; int n = 0; for (int j = 0; j < k; j++) { const Relief::P& e = r.at(x * r.ss + j % r.ss, y * r.ss + j / r.ss); if (!e.m) continue; n++; vec3 v; if (e.m == M_EYE || e.m == M_GOLD) { vec3 q = hexc(e.m == M_EYE ? RED : OCHRE); v = mix(q, vec3(1), .7f * powf(sat(e.nz), 3)); } else { v = mirror(vec3(e.nx, e.ny, e.nz), ph) * lerpf(.35f, 1, e.ao); if (e.pat < 1) v = v * lerpf(.35f, 1, e.pat); } s = s + vec3(sat(v.x), sat(v.y), sat(v.z)); } if (n) c.dot(x0 + x, y0 + y, pack(s * (1.f / n)), n / (float)k); }
}
static void aura(UI& c, const Relief& r, int x0, int y0, int m, u32 col, float a) {   // the light neon parts throw around them
    const int w = r.w / r.ss, h = r.h / r.ss, P = 14; const int W = w + 2 * P, H = h + 2 * P; std::vector<float> f((size_t)W * H, 0), g(f.size()); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) f[(size_t)(y + P) * W + x + P] = r.at(x * r.ss, y * r.ss).m == m; for (int pass = 0; pass < 3; pass++) for (int d = 0; d < 2; d++) { const int R = 4; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float s = 0; for (int i = -R; i <= R; i++) { int u = d ? x : x + i, v = d ? y + i : y; if (u >= 0 && v >= 0 && u < W && v < H) s += f[(size_t)v * W + u]; } g[(size_t)y * W + x] = s / (2 * R + 1); } f.swap(g); } for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) c.dot(x0 + x - P, y0 + y - P, col, std::min(.7f, f[(size_t)y * W + x] * a));
}
static float icoAt(vec3 q, float& edge) { const Shape& s = g_shape[D20]; float a = -1e9f, b = -1e9f; for (auto& f : s.n) { float d = dot(q, f); if (d > a) { b = a; a = d; } else if (d > b) b = d; } edge = a - b; return a - s.d; }   // unit size, corners at R
static void figPuddle(Relief& r) {   // a die melting into a pool
    const quat tilt = qmul(qaxis(vec3(1, 0, 0), .35f), qaxis(vec3(0, 1, 0), .45f)); const float K = 46 / g_shape[D20].R; static const float DROP[6][4] = { { -62, -8, 10, 6.5f }, { 66, 14, 0, 5 }, { 52, -20, 22, 8 }, { -48, 34, -8, 4 }, { -74, 22, 0, 3 }, { 78, -14, 10, 3.2f } };
    auto map = [=](vec3 p) { float e, d = icoAt(qrot(qconj(tilt), p - vec3(0, 26, 0)) * (1 / K), e) * K; d = smax(d, len(p - vec3(0, 26, 0)) - 43, 5); float R = len2(p.x, p.z * 1.0f), pool = ell(p - vec3(0, -58, 0), vec3(96, 9, 78)) + sinf(R * .17f - 1) * 1.3f * sat(R / 20); d = smin(d, limb(p, vec3(2, 0, 4), vec3(0, -52, 0), 13, 17), 20); d = smin(d, limb(p, vec3(-22, 2, 18), vec3(-25, -24, 20), 6, 3.4f), 8); d = smin(d, limb(p, vec3(24, 4, 20), vec3(26, -10, 22), 6, 3), 8); d = smin(d, pool, 26); for (auto& q : DROP) d = smin(d, ell(p - vec3(q[0], q[1], q[2]), vec3(q[3], q[3] * 1.15f, q[3])), 5); return nearer({ d, M_BODY }, { len(vec3(0, len2(p.x + p.y * .34f - 9, p.z * 1.0f) - 74, (p.y - 26) - p.x * .34f)) * .8f - 1.7f, M_EYE }); };
    carve(r, 232, 188, 2, 1, 0, -2, .30f, 130, map, [](vec3, vec3) { return 1.f; });
}
static void figStar(Relief& r, int w, int h, float unit) {   // a glint cast in metal, with a neon orbit
    auto map = [](vec3 p) { static const float A[8][2] = { { 0, 100 }, { 78, 0 }, { 0, -100 }, { -78, 0 }, { 30, 30 }, { 30, -30 }, { -30, -30 }, { -30, 30 } }; float d = len(p) - 17; for (int i = 0; i < 8; i++) d = smin(d, limb(p, vec3(0), vec3(A[i][0], A[i][1], 0), i < 4 ? 15.f : 9.f, .4f), i < 4 ? 15.f : 8.f); float c = cosf(.42f), s = sinf(.42f); vec3 o(p.x * c + p.y * s, -p.x * s + p.y * c, p.z), t(o.x, o.y * .30f + o.z * .954f, -o.y * .954f + o.z * .30f); d = smin(d, len(vec3(o.x - 61, o.y - 17, o.z - 20)) - 7.5f, 3); d = std::min(d, len(vec3(o.x + 66, o.y + 5, o.z - 34)) - 5); float ring = len2(len2(t.x, t.y) - 74, t.z); return nearer(nearer({ d, M_BODY }, { ring - 1.9f, M_GOLD }), { len2(len2(t.x, t.y) - 84, t.z) - .9f, M_EYE }); };
    carve(r, w, h, 2, unit, 0, 0, 0, 120, map, [](vec3, vec3) { return 1.f; });
}
static void figure(UI& c, const Relief& r, int x, int y, float ph) { aura(c, r, x, y, M_GOLD, OCHRE, 1.7f); aura(c, r, x, y, M_EYE, RED, 1.7f); cast(c, r, x, y, ph); }
static void makeArt() {
    static Relief puddle, star_; if (puddle.p.empty()) { figPuddle(puddle); figStar(star_, 232, 216, 1); }
    { UI& c = g_tree; c.jag = 0; c.w = 232; c.h = 196; c.px.assign((size_t)c.w * c.h, 0); figure(c, puddle, 0, 4, .7f); sparkle(c, 40, 26, 9, INK); sparkle(c, 196, 40, 6, INK); }
    { UI& c = g_wheel; c.jag = 0; c.w = 232; c.h = 222; c.px.assign((size_t)c.w * c.h, 0); figure(c, star_, 0, 3, 1.4f); sparkle(c, 34, 44, 7, INK); sparkle(c, 200, 178, 8, INK); }
}

// ---- the poured frame ----
struct Blade { float ax, ay, bx, by, ra, rb; int g = 0; };   // g: pieces of one curve, 0 for a piece on its own
static void curve(std::vector<Blade>& o, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, float r0, float r1) { const int N = 24, g = (int)o.size() + 1; float px = x0, py = y0, pr = r0; for (int i = 1; i <= N; i++) { float t = i / (float)N, u = 1 - t, a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, d = t * t * t, x = x0 * a + x1 * b + x2 * c + x3 * d, y = y0 * a + y1 * b + y2 * c + y3 * d, r = lerpf(r0, r1, powf(t, 1.3f)); o.push_back({ px, py, x, y, pr, r, g }); px = x; py = y; pr = r; } }
static void makeBack(int W, int H) {
    UI& c = g_back; c.jag = 0; const float cx = W / 2.f, a = cx - SIDE, y0 = (float)ROOF, y1 = (float)H - FOOT, sy = (float)H - CENTER; const bool day = luma(PAPER) > .5f;
    std::vector<Blade> bl; for (int s = -1; s < 2; s += 2) {   // mirrored, but never quite the same on both sides
        auto X = [=](float u) { return cx + s * u; }; float k = s > 0 ? 1.f : .82f; curve(bl, X(a + 4), y0 + 74, X(a + 16), y0 - 6, X(a - 40), y0 - 30, X(a - 210 * k), 13, 9, .3f); curve(bl, X(a - 40), y0 - 8, X(a - 90), y0 - 14, X(a - 120), 30, X(a - 170 - 60 * k), 27, 7, .3f);
        curve(bl, X(a - 16), y0 - 4, X(a - 22), y0 + 24, X(a - 34), y0 + 34, X(a - 38), y0 + 96 * k, 8, .3f); bl.push_back({ X(a - 74 * k), y0 - 8, X(a - 74 * k), y0 + 20 * k + 6, 7, 4.2f }); bl.push_back({ X(a - 74 * k), y0 + 41 * k, X(a - 74 * k), y0 + 44 * k, 3.4f, 4.2f }); if (s < 0) bl.push_back({ X(a - 112), y0 - 8, X(a - 112), y0 + 4, 7, 3.6f });
        curve(bl, X(a + 12), y1 - 90, X(a + 6), y1 + 4, X(a + 8), y1 + 40, X(a - 60 * k), y1 + 52, 8, .3f); if (a > 390) { curve(bl, X(a - 24), y1 + 10, X(a - 40), y1 + 44, X(a - 70), y1 + 30, X(394), y1 + 44 + 12 * k, 8, .3f); if (a > 470) curve(bl, X(a - 90), y1 + 12, X(a - 110), y1 + 34, X(a - 120), y1 + 26, X(410), y1 + 24, 5, .3f); }
    }
    auto hole = [=](float x, float y) { float r = y < (y0 + y1) / 2 ? 62.f : 34.f, qx = fabsf(x - cx) - a + r, qy = fabsf(y - (y0 + y1) / 2) - (y1 - y0) / 2 + r; return len2(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r; };
    auto rail = [=](float x, float y) { const float r = 22; float qx = fabsf(x - W / 2.f) - W / 2.f + 7 + r, qy = fabsf(y - H / 2.f) - H / 2.f + 7 + r; return len2(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r; };
    std::vector<float> f((size_t)W * H); parallelFor(H, 16, [&](int p, int q) { for (int y = p; y < q; y++) for (int x = 0; x < W; x++) {   // everything metal as one distance, so it runs together like drops
        float u = x + .5f, v = y + .5f, h = hole(u, v), g = fabsf(h - 12) - 5.4f - 2.2f * sinf(u * .017f + v * .011f + 1) * sinf(v * .013f - u * .006f + 2), d = g; float ring = fabsf(len2(u - cx, v - sy) - 74) - 5.5f; d = smin(d, ring, 26);
        float one = 1e9f; int cur = 0; if (h > -130 && h < 130) for (auto& b : bl) { if (!b.g || b.g != cur) { if (one < 60) d = smin(d, one, 7); one = 1e9f; cur = b.g; } if (u < std::min(b.ax, b.bx) - 40 || u > std::max(b.ax, b.bx) + 40 || v < std::min(b.ay, b.by) - 40 || v > std::max(b.ay, b.by) + 40) continue; float dx = b.bx - b.ax, dy = b.by - b.ay, t = sat(((u - b.ax) * dx + (v - b.ay) * dy) / std::max(1e-3f, dx * dx + dy * dy)); one = std::min(one, len2(u - b.ax - dx * t, v - b.ay - dy * t) - lerpf(b.ra, b.rb, t)); } if (one < 60) d = smin(d, one, 7);
        d = smin(d, fabsf(rail(u, v)) - 2.1f, 9); f[(size_t)y * W + x] = d;
    } });
    auto F = [&](int x, int y) { return f[(size_t)std::max(0, std::min(H - 1, y)) * W + std::max(0, std::min(W - 1, x))]; }; auto up = [](float d) { float s = sat(-d / 10.f); return sqrtf(std::max(0.f, 1 - (1 - s) * (1 - s))) * 10; };
    std::vector<float> hi((size_t)W * H), tmp((size_t)W * H); for (size_t i = 0; i < hi.size(); i++) hi[i] = f[i] < 0 ? up(f[i]) : 0;   // height of the metal, softened so that reflections run in clean lines
    for (int pass = 0; pass < 2; pass++) { parallelFor(H, 16, [&](int p, int q) { for (int y = p; y < q; y++) for (int x = 0; x < W; x++) { const float* r = &hi[(size_t)y * W]; tmp[(size_t)y * W + x] = (r[std::max(0, x - 1)] + 2 * r[x] + r[std::min(W - 1, x + 1)]) * .25f; } }); parallelFor(H, 16, [&](int p, int q) { for (int y = p; y < q; y++) for (int x = 0; x < W; x++) hi[(size_t)y * W + x] = (tmp[(size_t)std::max(0, y - 1) * W + x] + 2 * tmp[(size_t)y * W + x] + tmp[(size_t)std::min(H - 1, y + 1) * W + x]) * .25f; }); }
    auto Z = [&](int x, int y) { return hi[(size_t)std::max(0, std::min(H - 1, y)) * W + std::max(0, std::min(W - 1, x))]; }; auto slope = [&](int x, int y) { return vec3(Z(x - 1, y) - Z(x + 1, y), Z(x, y + 1) - Z(x, y - 1), 2); };
    parallelFor(H, 16, [&](int p, int q) { for (int y = p; y < q; y++) for (int x = 0; x < W; x++) {
        float u = x + .5f, v = y + .5f, h = hole(u, v), rr = len2(u - cx, v - sy), d = F(x, y), side = sat((u - cx) / (2 * a) + .5f); const u32 neon = across(side);
        // the wall behind: dark, lit from the corners, with a faint raster of dots
        vec3 col = hexc(PAPER); float gl = expf(-len2(u, v - H) / 330) , gr_ = expf(-len2(u - W, v) / 330), low = expf(-len2(u - W, (v - H) * .8f) / 420); float amt = day ? .20f : .26f; col = mix(col, hexc(RED), amt * gl); col = mix(col, hexc(OCHRE), amt * gr_); col = mix(col, hexc(mixc(RED, OCHRE, .5f)), amt * .5f * low);
        { float gx = fractf(u / 6) - .5f, gy = fractf(v / 6 + (((int)floorf(u / 6)) & 1) * .5f) - .5f, w = .5f + .5f * sinf(u * .021f + 2 * sinf(v * .013f)) * sinf(v * .017f + 1), k = sat((.10f + .20f * w - len2(gx, gy)) * 5); col = mix(col, hexc(INK), k * .055f); }
        if (rr < 74) { col = mix(hexc(deep()), hexc(neon), .30f * expf(-(70 - std::min(rr, 70.f)) / 13)); } float al = std::max(sat(h + .5f), sat(74.5f - rr));
        float sh = F(x - 2, y - 4); if (sh > 0) col = col * (1 - (day ? .28f : .5f) * expf(-sh / 5)); else col = col * (day ? .72f : .5f);   // the metal's shadow
        float nd = fabsf(h - 1.5f); if (rr > 76 || h > 40) { float g = expf(-nd / 5.5f); if (h > -30) { if (al > .98f) col = mix(col, hexc(neon), .75f * g); else if (al < .02f) { al = std::min(.29f, .55f * expf(-nd / 7)); col = hexc(neon); if (al < .01f) al = 0; } float core = sat(1.9f - nd); if (core > 0) { col = mix(mix(col, hexc(neon), core), vec3(1), .8f * sat(1 - nd)); al = std::max(al, core); } } }
        if (d < .5f) { vec3 m(0), s0 = slope(x, y) + vec3(.22f * sinf(v * .031f + u * .012f), .22f * sinf(u * .027f - v * .015f), 0), sx[2] = { slope(x - 1, y), slope(x + 1, y) }, sy[2] = { slope(x, y - 1), slope(x, y + 1) }, sm = slope(x, y); for (int k = 0; k < 9; k++) { float a = (k % 3 - 1) / 3.f, b = (k / 3 - 1) / 3.f; vec3 g = s0 + (sx[a > 0] - sm) * fabsf(a) + (sy[b > 0] - sm) * fabsf(b), e = mirror(norm(g), u * .006f + v * .009f); m = m + vec3(sat(e.x), sat(e.y), sat(e.z)) * (1 / 9.f); } m = m + hexc(neon) * (.55f * expf(-nd / 4) * (rr > 80 ? 1.f : 0.f)); float k = sat(.5f - d); if (al < .5f && k < 1) { col = m; al = std::max(al, k); } else { col = mix(col, vec3(sat(m.x), sat(m.y), sat(m.z)), k); al = std::max(al, k); } }
        c.px[(size_t)y * W + x] = al > 0 ? rgb(pack(col), (u32)(sat(al) * 255 + .5f)) : 0;
    } });
    for (int s = -1; s < 2; s += 2) { sparkle(c, cx + s * (a - 6), y0 + 22, 15, INK); sparkle(c, cx + s * (a - 214), 14, 6, INK); sparkle(c, cx + s * (a + 11), y1 + 4, 10, INK); }
}

// ---- the die that rolls: solid chrome, liquid while it is in the air ----
static bool melt(int cx, int cy, bool rolling) {
    static Relief r; static UI pic; static float soft = 0, turn = 0, wob = 0; static int rev = 0; static bool drawn = false; bool ho = !ui.blocked && !ui.active && len2(ui.in.mx - cx, ui.in.my - cy) < 64, dn = ui.active == -77 && ui.in.down; float want = rolling ? 1.f : dn ? .75f : ho ? .38f : 0.f, was = soft; soft += (want - soft) * .14f; if (fabsf(soft - want) < .004f) soft = want; ui.spot("Roll", cx, cy);
    bool move = soft != was || rolling || soft > 0; if (move) { wob += .10f + .10f * soft; turn += .10f * soft * soft; A.wantFrame = true; } const int N = 116; const float up_ = 9;
    if (move || !drawn || rev != g_rev) {
        rev = g_rev; drawn = true; const quat q = qmul(qaxis(vec3(1, 0, 0), .36f + turn * .6f), qaxis(vec3(0, 1, 0), .30f + turn)); const float K = 43 / g_shape[D20].R, m = soft, w = wob; vec3 dr[3]; for (int i = 0; i < 3; i++) { float a = w * (.5f + i * .13f) + i * 2.1f, R = 8 + 41 * smooth01(m * 1.5f - .5f); dr[i] = vec3(cosf(a) * R, sinf(a * 1.3f + i) * R * .55f, sinf(a) * R); }
        auto map = [=](vec3 p) { float e, d = smax(icoAt(qrot(qconj(q), p) * (1 / K), e) * K, len(p) - 41, 3); if (m > 0) { vec3 s = p * .075f; float b = len(p) - 32 + 4.2f * m * (sinf(s.x + w) * sinf(s.y * 1.3f - w * .7f) + sinf(s.z * 1.2f + w * .8f) * .8f); d = lerpf(d, b, smooth01(m)); for (auto& o : dr) d = smin(d, len(p - o) - 6.5f, 9); } return Near{ d * (m > 0 ? .85f : 1), M_BODY }; };
        auto pat = [=](vec3 p, vec3) { if (m > .5f) return 1.f; float e; icoAt(qrot(qconj(q), p) * (1 / K), e); return lerpf(sat(e * K / 1.8f), 1, m * 2); };
        carve(r, N, N, 2, 1, 0, 0, .06f, 70, map, pat); pic.w = pic.h = N; pic.px.assign((size_t)N * N, 0); cast(pic, r, 0, 0, .9f + wob * .25f);
    }
    float X = (float)cx, Y = (float)cy; bool lit = ho || dn || rolling; for (int j = cy - 72; j <= cy + 72; j++) for (int i = cx - 72; i <= cx + 72; i++) { float u = i + .5f - X, v = j + .5f - Y, l = len2(u, v), d = fabsf(l - 64); if (l > 70) continue; u32 c = across(u / 130 + .5f); float g = expf(-d / (lit ? 7.f : 4.5f)) * (lit ? .85f : .5f); ui.dot(i, j, c, g); ui.dot(i, j, c, sat(1.7f - d)); ui.dot(i, j, 0xFFFFFF, (lit ? .85f : .5f) * sat(1 - d)); }
    ui.blit(pic, cx - N / 2, cy - N / 2 - (int)up_); block(ui, X - 31, Y + 38, 62, 21, 4, deep()); tube(ui, X - 31, Y + 38, X + 31, Y + 59, 1.9f, lit ? RED : OCHRE, [=](float a, float b) { return ticket(a, b, X, Y + 48.5f, 31, 10.5f, 4); }); ui.textC(cx + 1, cy + 49 - g_pf.cap / 2, "ROLL", lit ? RED : INK);
    if (ho) ui.tip = "Throw the dice (Space)"; if (ho && ui.in.press) { ui.active = -77; ui.focus = 0; return true; } return false;
}
}
