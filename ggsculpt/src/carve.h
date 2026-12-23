// carve.h - carving by measured depths, the way Roman workshops did it: the carver knows how deep the stone may be taken at every
// place, and works down to that with smaller and smaller tools. Nothing here puts stone on. Where a tool is too thick to get in, it stays out.
#pragma once
#include "piece.h"
#include <thread>
#include <unordered_map>

struct Depths {
    // ---- shapes to measure from ----------------------------------------------------------------------------------------
    static float smin(float a, float b, float k) { const float h = tmax(k - fabsf(a - b), 0.0f) / k; return tmin(a, b) - h * h * k * .25f; }
    static float smax(float a, float b, float k) { return -smin(-a, -b, k); }
    static float ell(v3 p, v3 c, v3 r) { p = p - c; const v3 a = { p.x / r.x, p.y / r.y, p.z / r.z }, b = { a.x / r.x, a.y / r.y, a.z / r.z }; const float k0 = len(a), k1 = len(b); return k1 < 1e-6f ? -tmin(r.x, tmin(r.y, r.z)) : k0 * (k0 - 1) / k1; }
    static float cone(v3 p, v3 a, v3 b, float r1, float r2, float* at = 0) { const v3 d = b - a; const float t = clampv(dot(p - a, d) / dot(d, d), 0.0f, 1.0f); if (at) *at = t; return len(p - a - d * t) - lerpf(r1, r2, t); }
    static float line(v3 p, const v3* c, const float* r, int n, float* at = 0) { float best = 1e9f; for (int i = 0; i + 1 < n; i++) { float t; const float d = cone(p, c[i], c[i + 1], r[i], r[i + 1], &t); if (d < best) { best = d; if (at) *at = i + t; } } return best; }
    static float hash(int i, int s) { u32 h = (u32)i * 374761393u + (u32)s * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffffff) / 16777216.0f; }
    static float wob(float x, int s) { const float f = floorf(x), t = x - f, u = t * t * (3 - 2 * t); return lerpf(hash((int)f, s), hash((int)f + 1, s), u) * 2 - 1; }
    // Folds side by side, 0 in the channel to 1 on the ridge. No two are as wide or as high; the channels are sharp, the ridges round.
    static float folds(float u, int s) { u += .42f * wob(u * .9f, s); const float f = floorf(u), t = u - f, lean = .75f + .7f * hash((int)f, s + 5); return powf(sinf(3.14159f * powf(t, lean)), .72f) * (.35f + .65f * hash((int)f, s + 9)); }
    static float bell(v3 p, v3 c, float r) { const v3 d = p - c; return expf(-dot(d, d) / (r * r)); }

    // ---- the woman, half length ----------------------------------------------------------------------------------------
    float S = 1.15f; v3 hc, hR, hU, hZ; static constexpr float LIFE = .226f; // the head is measured in life size millimeters
    Depths() { hc = { -2, 209, 1 }; const float yaw = -17 * RAD, nod = 9 * RAD, lean = 7 * RAD; hZ = norm(v3{ sinf(yaw) * cosf(nod), -sinf(nod), cosf(yaw) * cosf(nod) }); hR = norm(cross({ 0, 1, 0 }, hZ)); hU = cross(hZ, hR); hR = turn(hR, hZ, lean); hU = turn(hU, hZ, lean); }
    v3 head(v3 p) const { p = p - hc; return v3{ dot(p, hR), dot(p, hU), dot(p, hZ) } * (1 / LIFE); }
    v3 fromHead(v3 q) const { return (hc + (hR * q.x + hU * q.y + hZ * q.z) * LIFE) * S; }
    static float face(v3 q) {
        const v3 a = { fabsf(q.x), q.y, q.z }; float d = ell(q, { 0, 32, -8 }, { 72, 83, 97 }); d = smin(d, ell(q, { 0, -28, 27 }, { 57, 84, 60 }), 20); d = smin(d, ell(a, { 33, -36, 51 }, { 24, 28, 25 }), 18); d = smin(d, ell(q, { 0, -99, 72 }, { 17, 14, 16 }), 16); d = smin(d, ell(q, { 0, -72, 63 }, { 26, 22, 25 }), 14);
        d = smin(d, cone(a, { 40, -58, 28 }, { 8, -99, 71 }, 13, 12), 18); d = smin(d, ell(a, { 21, -75, 58 }, { 17, 20, 18 }), 18); // the jaw
        d = smin(d, cone(a, { 7, 19, 83 }, { 47, 16, 62 }, 5.5f, 5), 9); d = smax(d, -ell(a, { 31, 0, 95 }, { 21, 13, 23 }), 8);
        d = smin(d, cone(q, { 0, 17, 80 }, { 0, -38, 100 }, 5.2f, 6.2f), 10); d = smin(d, ell(q, { 0, -41, 102 }, { 7.4f, 7.6f, 9 }), 6); d = smin(d, ell(a, { 10, -45, 91 }, { 5.6f, 6, 9 }), 7); d = smax(d, -ell(a, { 5.8f, -53.5f, 97 }, { 3.2f, 5, 5.5f }), 2);
        d = smax(d, -cone(q, { 0, -54, 101 }, { 0, -62, 101 }, 3, 4.5f), 4); // the groove under the nose
        static const v3 up[4] = { { 0, -68, 90.5f }, { 7, -66, 90.5f }, { 16, -69.5f, 86 }, { 24.5f, -73.5f, 77.5f } }; static const float ur[4] = { 4.2f, 4.7f, 3.7f, 1.2f }; d = smin(d, line(a, up, ur, 4), 2.5f);
        static const v3 lo[3] = { { 0, -79.5f, 88.5f }, { 10, -79, 87 }, { 22, -75, 78.5f } }; static const float lr[3] = { 5.8f, 5.2f, 1.5f }; d = smin(d, line(a, lo, lr, 3), 2.5f); d = smax(d, -cone(a, { 0, -91, 98 }, { 15, -89, 92 }, 10, 8), 8);
        static const v3 sl[4] = { { 0, -73.6f, 96 }, { 8, -72.6f, 95 }, { 17, -73.6f, 88.5f }, { 26, -74.6f, 79 } }; static const float sr[4] = { 1.5f, 1.5f, 1.4f, 1.8f }; d = smax(d, -line(a, sl, sr, 4), 1.6f);
        const v3 e = { 31, -1, 63 }; const float u = (a.x - e.x) / 15.2f, v = a.y - e.y - u * 1.1f, w = 1 - u * u, open = tmin(6.2f * w - v, v + 4.8f * w), ball = len(a - e); d = smin(d, smax(ball - 18.4f, open, .4f), 2.2f); d = smax(d, -smax(ball - 22, 1.2f - open, .4f), .4f); d = smax(d, -cone(a, { 19, 9.5f, 84 }, { 45, 9, 74 }, 1.6f, 1.6f), 2); /* the crease over the lid */ return tmin(d, ball - 15); }
    // hair parted in the middle and laid back in waves along the forehead
    static float hair(v3 q) { const float x = fabsf(q.x), e = (sqrtf((x / 57) * (x / 57) + ((q.y + 14) / 76) * ((q.y + 14) / 76)) - 1) * 62, w = atan2f(x, q.y + 14) * 70; float d = ell(q, { 0, 30, -8 }, { 79, 89, 101 }) + 7 * expf(-x * x / 14); const float t = e / 10 + .42f * sinf(w * .16f + (q.x < 0 ? .8f : 0)); d -= 7 * folds(t, q.x < 0 ? 31 : 32) + 1.5f * folds(t * 3.1f, 33) - 3; return smax(d, -e, 5); }
    static float veil(v3 q) { const float g = atan2f(q.x, tmax(q.y + 40, 1.0f)); float d = ell(q, { 0, 26, -14 }, { 96, 105, 113 }) - 5 * folds(q.z / 24 + g * .5f + 9, 41) * clampv((40 - q.z) / 50, 0.0f, 1.0f); const float edge = 32 - 7 * g * g + 3 * sinf(g * 5); return smax(d, q.z - edge, 5); }

    // The hand: fingers bent over the edge of the veil. Everything starts at the wrist.
    static float hand(v3 p) {
        const v3 w = { -17.5f, 140, 34 }, d = norm(v3{ .60f, .79f, .03f }), o = norm(v3{ -.22f, .12f, 1 } - d * dot(v3{ -.22f, .12f, 1 }, d)), c = cross(o, d); // c: to the thumb
        static const float off[4] = { 6.3f, 2.2f, -1.9f, -5.7f }, reach[4] = { 21, 21.6f, 20.4f, 18.2f }, L[4][3] = { { 9.4f, 5.8f, 4.8f }, { 10.4f, 6.5f, 5 }, { 9.6f, 6.1f, 4.9f }, { 7.6f, 4.6f, 4.2f } }, B[4][3] = { { 14, 34, 18 }, { 24, 52, 24 }, { 32, 60, 26 }, { 38, 62, 26 } };
        float palm = 1e9f, all = 1e9f; for (int i = 0; i < 4; i++) { const v3 k = w + d * reach[i] + c * off[i] + o * (.7f - .13f * (i - 1) * (i - 1)); palm = smin(palm, cone(p, w + c * (off[i] * .42f), k, 3.7f, 2.65f), 3.2f); float g = 0, r = 2.2f - (i == 3 ? .3f : 0), f = 1e9f; v3 q = k; v3 dr = d;
            for (int j = 0; j < 3; j++) { g += B[i][j] * RAD; dr = d * cosf(g) - o * sinf(g) + c * (.05f * (1.2f - i)); const v3 n = q + dr * L[i][j]; f = smin(f, cone(p, q, n, r, r * .87f), .7f); if (j < 2) f = smin(f, len(p - n) - r * .93f, .5f); q = n; r *= .89f; }
            const v3 back = norm(o * cosf(g) + d * sinf(g)), nail = q - dr * .9f + back * (r * .72f), s = p - nail; f = smin(f, ell({ dot(s, c), dot(s, dr), dot(s, back) }, { 0, 0, 0 }, { 1.15f, 1.9f, .85f }), .15f); all = smin(all, f, .35f); }
        const v3 b = w + d * 4 + c * 4.6f - o * 1.2f, j1 = b + norm(d * .72f + c * .70f) * 9.5f, j2 = j1 + norm(d * .95f + c * .22f - o * .12f) * 7.2f, j3 = j2 + norm(d * .95f + c * -.02f - o * .22f) * 5.4f; palm = smin(palm, cone(p, w + c * 2, j1, 3.6f, 2.5f), 3); float th = smin(cone(p, j1, j2, 2.5f, 2.2f), cone(p, j2, j3, 2.3f, 1.75f), .7f); return smin(smin(palm, th, 1.2f), all, 1.3f); }

    float woman(v3 p) const {
        // the body
        const v3 bR = { -15, 133, 14 }, bL = { 16, 135, 13 }; float t = ell(p, { 0, 128, -3 }, { 33, 44, 23 }); t = smin(t, cone(p, { -34, 157, -4 }, { 36, 161, -5 }, 11.5f, 11.5f), 14); t = smin(t, smin(len(p - bR) - 14, len(p - bL) - 14, 5), 9); t = smin(t, ell(p, { 1, 94, -2 }, { 28, 30, 20 }), 12); t = smin(t, smin(ell(p, { 4, 50, -4 }, { 48, 37, 30 }), ell(p, { 2, -10, -1 }, { 45, 96, 30 }), 12), 18); t = smin(t, ell(p, { 1, 72, 8 }, { 25, 22, 17 }), 14); t = smin(t, cone(p, { -18, 52, 8 }, { -21, 10, 16 }, 21, 17), 12);
        // folds over the chest pull toward the left shoulder, those below toward the left arm
        if (t < 12) { const v2 e1 = { 46 - p.x, 188 - p.y }, e2 = { 36 - p.x, 156 - p.y }; const float a1 = atan2f(e1.y, e1.x), r1 = len(e1), a2 = atan2f(e2.y, e2.x), r2 = len(e2); const float taut = 1 - .6f * bell(p, { -15, 133, 28 }, 13) - .5f * bell(p, { 16, 135, 27 }, 12), hip = 1 - .72f * bell(p, { -24, 44, 30 }, 25);
            const float f1 = tmin(r1 * .04f, 2.6f) * taut * clampv((p.x + 26) / 20, .12f, 1.0f) * folds(a1 / .105f + .8f * wob(r1 * .03f, 3), 11), f2 = tmin(r2 * .04f, 4.4f) * hip * folds(a2 / .083f + 1.1f * wob(r2 * .02f, 4) + r2 * .005f, 12), w = clampv((p.y - 92 - p.x * .2f) / 10, 0.0f, 1.0f); t -= lerpf(f2, f1, w) - 1; }
        float d = smin(t, cone(p, { 30, 134, -8 }, { 41, 100, -5 }, 10, 11), 5); // no daylight between arm and body: marble would break there
        // the neckline of the dress, in small hanging folds
        { const float n = smax(ell(p, { -1, 160, 0 }, { 19, 22, 18 }), p.z * -1 + 4, 3), r = sqrtf(p.x * p.x + (p.y - 186) * (p.y - 186)); d = smin(d, n - .9f * folds(r / 3.1f, 14), 1.5f); }
        // the end of the cloak, hanging from the left arm
        { const float x = p.x + p.z * .35f; float c = ell(p, { 47, 60, 9 }, { 13, 60, 15 }); c -= 4 * folds(x / 6.2f + .5f * wob(p.y * .03f, 6), 15) - 2; d = smin(d, c, 1.5f); }
        // the arms, wrapped
        const v3 sR = { -41, 158, -3 }, eR = { -41, 102, 17 }, wR = { -17.5f, 140, 34 }, sL = { 42, 160, -5 }, eL = { 51, 104, 5 }, wL = { -4, 97, 33 }; float at;
        { float u = cone(p, sR, eR, 13, 11.5f, &at); u -= 2.8f * folds((p.z * .8f - p.x * .6f + p.y * .22f) / 5.8f + .3f * wob(p.y * .04f, 7), 16) * clampv(at * 3, .2f, 1.0f) * clampv((1.05f - at) * 4, .2f, 1.0f) - .8f; d = smin(d, u, 4); } // long folds, running down from the shoulder
        { const v3 end = eR + (wR - eR) * .84f, ax = norm(wR - eR); float u = cone(p, eR, end, 12, 7.6f, &at); const v3 s = p - eR; u -= 1.9f * folds((dot(s, ax) * .62f + .9f * s.x - .5f * s.z) / 6.2f + .5f * wob(s.y * .07f, 24), 17) * clampv(at * 3, 0.0f, 1.0f) - .7f; u = smax(u, dot(p - end, ax) - 1.5f, 1.2f); d = smin(d, u, 5); d = tmin(d, cone(p, eR, wR, 6.5f, 3.9f)); }
        { float u = cone(p, sL, eL, 13, 12, &at); u -= 2.3f * folds((p.z * .85f + p.x * .55f + p.y * .30f) / 7.4f + .5f * wob(p.y * .05f, 18), 18) * clampv(at * 2.5f, .1f, 1.0f) - .8f; d = smin(d, u, 4); }
        // the left forearm goes under the right elbow, with the hand in the cloth
        { float u = smin(cone(p, eL, wL, 12, 8.6f), cone(p, wL, { -41, 101, 15 }, 8.6f, 6), 6); u -= 2.2f * folds((p.y * 1.0f + p.x * .22f - p.z * .2f) / 5.8f + .5f * wob(p.x * .05f, 8), 19) - .8f; d = smin(d, u, 2); }
        // the thick roll of the cloak around the waist
        { static const v3 c[6] = { { -43, 50, -16 }, { -41, 56, 6 }, { -27, 67, 21 }, { -2, 78, 26 }, { 26, 89, 22 }, { 48, 102, 4 } }; static const float r[6] = { 6, 7.5f, 7.5f, 6.5f, 5.5f, 6 }; float u = line(p, c, r, 6, &at); const float mid = lerpf(c[tmin((int)at, 4)].y, c[tmin((int)at + 1, 5)].y, at - (int)at); u -= 2.6f * folds((p.y - mid) / 4.6f + at * .55f + 20, 20) - 1; d = smin(d, u, 4); }
        // the veil from the head to the shoulders, hollow around the neck
        const v3 q = head(p); { float u = ell(p, { -1, 188, -11 }, { 28.5f, 48, 22 }); u = smin(u, cone(p, { -34, 160, -6 }, { 34, 163, -6 }, 12.5f, 12.5f), 16); u -= 2.4f * folds((fabsf(p.x) + .10f * (p.y - 180) + .5f * p.z) / 5.6f + (p.x < 0 ? 30 : 60), 21) - 1; u = smax(u, -ell(p, { -1, 184, 17 }, { 20, 34, 18 }), 2); d = smin(d, u, 1.6f); }
        // its edge is one rolled hem, over the crown and down both sides; the folds in it run along it
        const auto W = [&](float x, float y, float z) { return hc + (hR * x + hU * y + hZ * z) * LIFE; }; const auto across = [&](const v3* c, int n, float t) { const int i = tmin((int)t, n - 2); return p.x - lerpf(c[i].x, c[i + 1].x, t - i); };
        { const v3 c[9] = { W(0, 120, 23), W(-35, 111, 24), W(-62, 91, 24), W(-92, 28, 20), { -23.5f, 194, 8 }, { -19, 176, 17 }, { -11, 161, 26 }, { -2, 145, 29 }, { 7, 116, 18 } }; static const float r[9] = { .9f, 1.0f, 1.4f, 2.2f, 3, 3.8f, 4, 4, 2.5f }; float u = line(p, c, r, 9, &at); u -= (1.2f * folds(across(c, 9, at) / 3.0f + 20.5f, 22) - .4f) * clampv(at - 2.5f, 0.0f, 1.0f); d = smin(d, u, 4); }
        { const v3 c[8] = { W(0, 120, 23), W(35, 111, 24), W(62, 91, 24), W(92, 28, 20), { 22, 194, 5 }, { 24, 178, 9 }, { 34, 166, 10 }, { 46, 158, 0 } }; static const float r[8] = { .9f, 1.0f, 1.4f, 2.2f, 3, 3.4f, 3.6f, 3 }; float u = line(p, c, r, 8, &at); u -= (1.0f * folds(across(c, 8, at) / 3.2f + 20.5f, 23) - .4f) * clampv(at - 2.5f, 0.0f, 1.0f); d = smin(d, u, 5); }
        // the neck, the head and the hand
        d = tmin(d, smin(cone(p, { -.5f, 160, -3 }, hc + hU * -14 + hZ * 1, 13, 11.6f), 1e9f, 1)); if (len(q) < 190) { d = smin(d, face(q) * LIFE, 1.2f); d = tmin(d, tmin(hair(q), veil(q)) * LIFE); } d = tmin(d, hand(p));
        // below and behind, the block stays as it came from the quarry
        const float back = ell(p, { 2, 14, -32 }, { 45, 84, 26 }) - 3 * wob(p.x * .05f + p.y * .03f, 25), foot = p.y - 17; return tmin(d, tmin(back, foot)); }
    virtual ~Depths() {}
    virtual float want(v3 p) const { return woman(p * (1 / S)) * S; }

    // ---- true distances, worked out once --------------------------------------------------------------------------------
    struct Net { v3 lo; float h; int n[3]; std::vector<float> d; bool has(v3 p, float m = 0) const { const v3 q = (p - lo) * (1 / h); return q.x >= m && q.y >= m && q.z >= m && q.x < n[0] - 1.01f - m && q.y < n[1] - 1.01f - m && q.z < n[2] - 1.01f - m; }
        float at(v3 p) const { v3 q = (p - lo) * (1 / h); q.x = clampv(q.x, 0.0f, n[0] - 1.01f); q.y = clampv(q.y, 0.0f, n[1] - 1.01f); q.z = clampv(q.z, 0.0f, n[2] - 1.01f); const int x = (int)q.x, y = (int)q.y, z = (int)q.z; const float fx = q.x - x, fy = q.y - y, fz = q.z - z; const size_t X = n[0], Y = X * n[1]; const float* e = &d[x + X * y + Y * z]; auto l = [&](const float* k) { return lerpf(lerpf(k[0], k[1], fx), lerpf(k[X], k[X + 1], fx), fy); }; return lerpf(l(e), l(e + Y), fz); } };
    std::vector<Net> nets; // finest first
    template<class F> static void share(int n, F f) { const int T = clampv((int)std::thread::hardware_concurrency() / 2, 1, 8); std::vector<std::thread> t; for (int k = 0; k < T; k++) t.emplace_back([=] { for (int i = k; i < n; i += T) f(i); }); for (auto& x : t) x.join(); }
    void measure(v3 lo, v3 hi, float h) {
        Net N; N.lo = lo; N.h = h; N.n[0] = (int)((hi.x - lo.x) / h) + 2; N.n[1] = (int)((hi.y - lo.y) / h) + 2; N.n[2] = (int)((hi.z - lo.z) / h) + 2; const int nx = N.n[0], ny = N.n[1], nz = N.n[2]; const size_t Y = (size_t)nx * ny; std::vector<float> w(Y * nz); N.d.assign(Y * nz, 60.0f); float* W = w.data(); float* D = N.d.data();
        share(nz, [=](int z) { for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) W[x + (size_t)nx * y + Y * z] = want(lo + v3{ (float)x, (float)y, (float)z } * h); });
        std::vector<u8> fix(Y * nz, 0); u8* K = fix.data(); share(nz, [=](int z) { for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) { const size_t i = x + (size_t)nx * y + Y * z; const int c[3] = { x, y, z }, n[3] = { nx, ny, nz }; const size_t st[3] = { 1, (size_t)nx, Y }; bool edge = false; float g = 0; for (int k = 0; k < 3; k++) { const float a = c[k] ? W[i - st[k]] : W[i], b = c[k] + 1 < n[k] ? W[i + st[k]] : W[i]; if ((a < 0) != (W[i] < 0) || (b < 0) != (W[i] < 0)) edge = true; const float s = tmax(fabsf(a - W[i]), fabsf(b - W[i])); g += s * s; } if (edge) { K[i] = 1; D[i] = clampv(W[i] * h / tmax(sqrtf(g), .5f * h), -h, h); } else if (W[i] < 0) { K[i] = 1; D[i] = tmax(W[i], -8.0f) - h * .5f; } } });
        for (int s = 0; s < 8; s++) for (int kz = 0; kz < nz; kz++) { const int z = s & 4 ? nz - 1 - kz : kz; for (int ky = 0; ky < ny; ky++) { const int y = s & 2 ? ny - 1 - ky : ky; for (int kx = 0; kx < nx; kx++) { const int x = s & 1 ? nx - 1 - kx : kx; const size_t i = x + (size_t)nx * y + Y * z; if (K[i]) continue;
            float a = tmin(x ? D[i - 1] : 60.0f, x + 1 < nx ? D[i + 1] : 60.0f), b = tmin(y ? D[i - nx] : 60.0f, y + 1 < ny ? D[i + nx] : 60.0f), c = tmin(z ? D[i - Y] : 60.0f, z + 1 < nz ? D[i + Y] : 60.0f); a = tmax(a, 0.0f); b = tmax(b, 0.0f); c = tmax(c, 0.0f); if (a > b) std::swap(a, b); if (b > c) std::swap(b, c); if (a > b) std::swap(a, b);
            float v = a + h; if (v > b) { v = .5f * (a + b + sqrtf(tmax(0.0f, 2 * h * h - (a - b) * (a - b)))); if (v > c) { const float q = a + b + c; v = (q + sqrtf(tmax(0.0f, q * q - 3 * (a * a + b * b + c * c - h * h)))) / 3; } } if (v < D[i]) D[i] = v; } } }
        nets.insert(nets.begin(), std::move(N)); }
    // A fine net knows nothing of what lies outside it, so its word only counts for what is nearer than its own border
    float dist(v3 p) const { for (size_t i = 0; i + 1 < nets.size(); i++) { const Net& n = nets[i]; if (!n.has(p, 1)) continue; const v3 q = p - n.lo; float rim = 1e9f; const float c[3] = { q.x, q.y, q.z }; for (int k = 0; k < 3; k++) rim = tmin(rim, tmin(c[k], (n.n[k] - 1) * n.h - c[k])); const float d = n.at(p); if (d < rim) return d; } return nets.back().at(p); }
    v3 slope(v3 p, float e) const { return norm(v3{ dist(p + v3{ e, 0, 0 }) - dist(p - v3{ e, 0, 0 }), dist(p + v3{ 0, e, 0 }) - dist(p - v3{ 0, e, 0 }), dist(p + v3{ 0, 0, e }) - dist(p - v3{ 0, 0, e }) }, { 0, 0, 1 }); }
    // What has been knocked off already, in cells of 2 mm, so that nobody hits the air
    static constexpr int GX = 100, GY = 172, GZ = 74; std::vector<u8> gone = std::vector<u8>(GX * GY * GZ, 0);
    static bool cell(v3 p, int& i) { const int x = (int)floorf(p.x / 2) + GX / 2, y = (int)floorf(p.y / 2), z = (int)floorf(p.z / 2) + GZ / 2; if (x < 0 || y < 0 || z < 0 || x >= GX || y >= GY || z >= GZ) return false; i = x + GX * (y + GY * z); return true; }
    // How long a blow from q outward has to be to hit stone at all; 0 if there is none left
    float stone(v3 q, v3 out, v3 r, v3 u, float R, v3 half) const { float last = 0; for (float t = -R * .9f; t < 360; t += 1.5f) { const v3 c = q + out * t; if (t > R && (fabsf(c.x) > half.x + R || c.y > half.y + R || fabsf(c.z) > half.z + R)) break; const float k = t < 0 ? sqrtf(tmax(0.0f, R * R - t * t)) * .9f : R * .9f; for (int j = 0; j < 9; j++) { const float g = j * .7854f; const v3 s = j == 8 ? c : c + (r * cosf(g) + u * sinf(g)) * k; int i; if (fabsf(s.x) < half.x && s.y < half.y && s.y > 0 && fabsf(s.z) < half.z && cell(s, i) && !gone[i]) { last = tmax(t, 1.0f); break; } } } return last; }
    void took(v3 q, v3 out, float L, float R) { if (R < 2) return; const v3 e = q + out * L; const v3 lo = { tmin(q.x, e.x) - R, tmin(q.y, e.y) - R, tmin(q.z, e.z) - R }, hi = { tmax(q.x, e.x) + R, tmax(q.y, e.y) + R, tmax(q.z, e.z) + R }; for (float z = lo.z; z <= hi.z; z += 2) for (float y = lo.y; y <= hi.y; y += 2) for (float x = lo.x; x <= hi.x; x += 2) { int i; if (!cell({ x, y, z }, i)) continue; const v3 m = { (floorf(x / 2) + .5f) * 2, (floorf(y / 2) + .5f) * 2, (floorf(z / 2) + .5f) * 2 }; if (cone(m, q, e, R, R) < -1.2f) gone[i] = 1; } }
    // How far a round tool of that size gets along a line before it would take too much. -1: it never touches. -2: it skims along so
    // closely that the search gave up, which says nothing about what comes after.
    float sink(v3 o, v3 d, float R, float far_) const { float t = 0; for (int i = 0; i < 400; i++) { if (t >= far_) return -1; const float e = dist(o + d * t) - R; if (e < .012f) return t; t += tmax(e * .92f, .012f); } return -2; }
};
