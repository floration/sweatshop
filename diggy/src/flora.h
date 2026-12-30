// flora.h - rainforest trees with real leaves, and grass. Every tree comes in three versions with the same trunk and branches: from close by
// it has many small leaves, from afar few large ones.
#pragma once
#include "ui.h"
#include "render.h"

typedef Vtx DVtx_;
struct Flora {
    std::vector<DVtx_>& o; u32 rs;
    Flora(std::vector<DVtx_>& out, u32 seed) : o(out), rs(seed * 7919 + 13) {}
    float r01() { return rnd01(rs); } float r(float a, float b) { return a + (b - a) * r01(); }
    void vert(vec3 p, vec3 n, vec3 c, int m) { DVtx_ v; v.x = p.x; v.y = p.y; v.z = p.z; v.u = v.v = 0; v.r = (u8)(clampf(c.x, 0, 1) * 255); v.g = (u8)(clampf(c.y, 0, 1) * 255); v.b = (u8)(clampf(c.z, 0, 1) * 255); v.m = (u8)m; v.nx = (i8)(clampf(n.x, -1, 1) * 127); v.ny = (i8)(clampf(n.y, -1, 1) * 127); v.nz = (i8)(clampf(n.z, -1, 1) * 127); v.pad = 0; o.push_back(v); }
    void limb(vec3 a, vec3 b, float ra, float rb, int sides, vec3 c) {
        vec3 d = norm(b - a), x = norm(cross(d, fabsf(d.y) > .9f ? V(1, 0, 0) : UP)), y = cross(d, x);
        for (int i = 0; i < sides; i++) { float s = i * 2 * PI / sides, t = (i + 1) * 2 * PI / sides; vec3 n = x * cosf(s) + y * sinf(s), m = x * cosf(t) + y * sinf(t), c0 = c * (.88f + .24f * r01()); vert(a + n * ra, n, c0, 0); vert(a + m * ra, m, c0, 0); vert(b + m * rb, m, c, 0); vert(a + n * ra, n, c0, 0); vert(b + m * rb, m, c, 0); vert(b + n * rb, n, c, 0); }
    }
    void leaf(vec3 p, vec3 n, float l, vec3 c) {
        vec3 a = norm(V(r(-1, 1), r(-1, .35f), r(-1, 1)) + n * .5f), s = norm(cross(a, n)) * (l * .27f), q = p + a * (l * .45f) + n * (l * .06f), e = p + a * l - UP * (l * .12f);
        vert(p, n, c * .82f, 6); vert(q + s, n, c, 6); vert(e, n, c * 1.06f, 6); vert(p, n, c * .82f, 6); vert(e, n, c * 1.06f, 6); vert(q - s, n, c * .93f, 6);
    }
    // kind 0: a tall flat-topped giant, 1: a lower round one
    void tree(int kind, int lod) {
        const float Ht = kind ? 8.5f : 11.5f; const int sides = lod == 0 ? 10 : lod == 1 ? 7 : 4, leaves = lod == 0 ? 44 : lod == 1 ? 15 : 5; const float ls = lod == 0 ? .52f : lod == 1 ? .92f : 1.7f;
        vec3 bark = kind ? V(.36f, .28f, .21f) : V(.47f, .41f, .34f), leafC = kind ? V(.17f, .37f, .10f) : V(.26f, .43f, .12f), lean = V(r(-.9f, .9f), 0, r(-.9f, .9f)); auto trunk = [&](float t) { return V(lean.x * t * t, Ht * t, lean.z * t * t); }; const float R0 = kind ? .42f : .36f;
        for (int i = 0; i < 6; i++) { float t0 = i / 6.f, t1 = (i + 1) / 6.f; limb(trunk(t0) - UP * (i ? 0.f : .4f), trunk(t1), R0 * (i ? 1 - .62f * t0 : 1.35f), R0 * (1 - .62f * t1), sides, bark); }
        const float turn = r(0, 6); for (int i = 0; i < 6; i++) {      // roots that stand out like walls
            float a = turn + i * 1.047f + r(-.2f, .2f), up = r(1.1f, 2.2f), away = r(.9f, 1.7f); if (lod == 2) continue; vec3 d = V(cosf(a), 0, sinf(a)), s = cross(d, UP), top = trunk(up / Ht) + d * R0 * .8f, lo = V(0, -.35f, 0) + d * away, in = V(0, -.35f, 0) + d * R0 * .6f, mid = d * (away * .5f) + UP * (up * .3f); const float w = .07f;
            for (int e = -1; e < 2; e += 2) { vec3 n = norm(s * (float)e + d * .2f), q = s * (e * w); vert(in + q, n, bark * .8f, 0); vert(lo + q, n, bark * .8f, 0); vert(mid + q, n, bark, 0); vert(in + q, n, bark * .8f, 0); vert(mid + q, n, bark, 0); vert(top, n, bark, 0); } vec3 n = norm(d + UP); vert(lo - s * w, n, bark, 0); vert(lo + s * w, n, bark, 0); vert(mid + s * w, n, bark * 1.1f, 0); vert(lo - s * w, n, bark, 0); vert(mid + s * w, n, bark * 1.1f, 0); vert(mid - s * w, n, bark * 1.1f, 0); vert(mid - s * w, n, bark * 1.1f, 0); vert(mid + s * w, n, bark * 1.1f, 0); vert(top, n, bark * 1.1f, 0); }
        vec3 heart = trunk(1) - UP * (kind ? .6f : 1.6f); std::vector<vec3> tuft; const int nl = 7; float g = r(0, 6);
        for (int i = 0; i < nl; i++) {
            float t = (kind ? .50f : .66f) + (kind ? .46f : .33f) * i / (nl - 1), a = g + i * 2.4f, l = (kind ? 3.0f : 4.1f) * (1.15f - .45f * (t - .5f) * 2 * (kind ? 1.f : .5f)) * r(.85f, 1.15f); vec3 d = V(cosf(a), 0, sinf(a)), p = trunk(t), m = p + d * (l * .55f) + UP * (l * (kind ? .22f : .42f)), e = p + d * l + UP * (l * (kind ? .42f : .58f)); float w = .15f * (1.3f - t * .6f);
            limb(p, m, w, w * .7f, tmax(3, sides - 4), bark); limb(m, e, w * .7f, w * .35f, tmax(3, sides - 4), bark); tuft.push_back(e);
            for (int j = 0; j < 3; j++) { float b = a + (j - 1) * .95f + r(-.25f, .25f); vec3 q = mix(m, e, .35f + .3f * j) + V(cosf(b), r(.05f, .5f), sinf(b)) * r(1.1f, 1.8f); if (lod < 2) limb(mix(m, e, .2f + .3f * j), q, w * .4f, w * .15f, 3, bark); tuft.push_back(q); }
        }
        vec3 top = trunk(1); for (int j = 0; j < 3; j++) { float b = g + j * 2.1f; vec3 q = top + V(cosf(b) * .9f, r(.3f, .9f), sinf(b) * .9f); if (lod < 2) limb(top, q, .07f, .03f, 3, bark); tuft.push_back(q); } if (lod == 2) limb(top, tuft[4], .1f, .03f, 3, bark);
        u32 keep = rs; for (size_t i = 0; i < tuft.size(); i++) { rs = keep + (u32)i * 977 + 5; float rad = r(.95f, 1.45f); vec3 hue = leafC * r(.82f, 1.18f); hue.x *= r(.85f, 1.25f);
            for (int k = 0; k < leaves; k++) { vec3 d = norm(V(r(-1, 1), r(-1, 1), r(-1, 1))); float u = .35f + .65f * sqrtf(r01()); vec3 p = tuft[i] + V(d.x * rad, d.y * rad * .62f, d.z * rad) * u, n = norm(d * .7f + norm(p - heart) * .9f + UP * .35f); leaf(p, n, ls * r(.75f, 1.25f), hue * (.62f + .30f * u + .22f * d.y)); } }
    }
    void grass(int kind) {
        const int nb = 9; vec3 base = kind == 0 ? V(.20f, .36f, .10f) : kind == 1 ? V(.27f, .42f, .13f) : V(.34f, .44f, .17f); for (int i = 0; i < nb; i++) {
            float a = r(0, 6.28f), h = r(.12f, .30f) * (kind == 2 ? 1.3f : 1), w = r(.007f, .013f), out = r(.03f, .13f), b = a + r(-.7f, .7f); vec3 p = V(cosf(a), 0, sinf(a)) * r(0, .09f) - UP * .02f, d = V(cosf(b), 0, sinf(b)), s = cross(d, UP) * w, m = p + d * (out * .35f) + UP * (h * .6f), e = p + d * out + UP * h, n = norm(UP + d * .25f), c = base * r(.8f, 1.2f);
            vert(p - s, n, c * .6f, 6); vert(p + s, n, c * .6f, 6); vert(m + s * .8f, n, c, 6); vert(p - s, n, c * .6f, 6); vert(m + s * .8f, n, c, 6); vert(m - s * .8f, n, c, 6); vert(m - s * .8f, n, c, 6); vert(m + s * .8f, n, c, 6); vert(e, n, c * 1.2f, 6); }
    }
};
