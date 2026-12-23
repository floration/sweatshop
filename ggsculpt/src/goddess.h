// goddess.h - how deep the stone may be taken for the Aphrodite: a standing figure, fully draped, weight on her left leg, the right arm
// raised with a phone, two stacked cups in the left hand, sandals, and a scallop shell at her feet. Stance, robe and sandals follow the
// Hera Barberini in the Vatican. Only depths to carve down to, see carve.h.
#pragma once
#include "carve.h"

struct Goddess : Depths {
    struct Frame { v3 o, x, y, z; v3 in(v3 p) const { p = p - o; return { dot(p, x), dot(p, y), dot(p, z) }; } v3 out(v3 q) const { return o + x * q.x + y * q.y + z * q.z; } };
    // A smooth line through a few points, with a thickness that changes along it. ax and m: its direction and middle at the nearest place
    struct Rope { std::vector<v3> c; std::vector<float> r; v3 lo, hi; int per = 9;
        Rope() {} Rope(const std::vector<v3>& p, const std::vector<float>& w) { const int n = (int)p.size() - 1; lo = { 1e9f, 1e9f, 1e9f }; hi = -lo; float fat = 0; for (int i = 0; i <= n * per; i++) { const int k = tmin(i / per, n - 1); const float t = (i - k * per) / (float)per; const v3 A = p[tmax(k - 1, 0)], B = p[k], C = p[k + 1], D = p[tmin(k + 2, n)]; const v3 q = (B * 2 + (C - A) * t + (A * 2 - B * 5 + C * 4 - D) * (t * t) + (B * 3 - A - C * 3 + D) * (t * t * t)) * .5f; c.push_back(q); r.push_back(lerpf(w[k], w[k + 1], t)); lo = { tmin(lo.x, q.x), tmin(lo.y, q.y), tmin(lo.z, q.z) }; hi = { tmax(hi.x, q.x), tmax(hi.y, q.y), tmax(hi.z, q.z) }; fat = tmax(fat, r.back()); } const v3 f = { fat, fat, fat }; lo = lo - f; hi = hi + f; }
        float at(v3 p, float& t, v3& m, v3& ax) const { t = 0; m = c[0]; ax = { 0, 1, 0 }; const v3 o = { tmax(0.0f, tmax(lo.x - p.x, p.x - hi.x)), tmax(0.0f, tmax(lo.y - p.y, p.y - hi.y)), tmax(0.0f, tmax(lo.z - p.z, p.z - hi.z)) }; const float far_ = len(o); if (far_ > 14) return far_; float best = 1e9f; for (size_t i = 0; i + 1 < c.size(); i++) { float k; const float d = cone(p, c[i], c[i + 1], r[i], r[i + 1], &k); if (d < best) { best = d; t = (i + k) / per; m = c[i] + (c[i + 1] - c[i]) * k; const v3 a = c[i + 1] - c[i > 0 ? i - 1 : 0], b = c[i + 2 < c.size() ? i + 2 : i + 1] - c[i]; ax = norm(a * (1 / len(a)) * (1 - k) + b * (1 / len(b)) * k); } } return best; }
        float at(v3 p) const { float t; v3 m, a; return at(p, t, m, a); } };
    static constexpr float K = .163f; // life size to this figure
    v3 shift = { 7, 0, -9 }; // from the figure to the block
    Frame phone, cup, footR, footL, shell; v3 sR, eR, wR, sL, eL, wL; Rope armR, armL, roll, strip, lock;
    v3 head(v3 p) const { p = p - hc; return v3{ dot(p, hR), dot(p, hU), dot(p, hZ) } * (1 / K); }
    Goddess() {
        S = 1; hc = { -4, 275, 3 }; const float yaw = -30 * RAD, nod = -5 * RAD, lean = 7 * RAD; hZ = norm(v3{ sinf(yaw) * cosf(nod), -sinf(nod), cosf(yaw) * cosf(nod) }); hR = norm(cross({ 0, 1, 0 }, hZ)); hU = cross(hZ, hR); hR = turn(hR, hZ, lean); hU = turn(hU, hZ, lean);
        sR = { -30, 242, -2 }; eR = { -66, 243, 24 }; sL = { 31, 237, -3 }; eL = { 40, 191, -8 }; wL = { 50, 199, 26 };
        // the phone looks at her: its screen toward the face, its back out. x: the edge the fingers go around, y: up, z: out of its back
        { const v3 c = { -63, 306, 46 }, n = norm(c - hc), u = norm(v3{ -.05f, 1, 0 } - n * dot(v3{ -.05f, 1, 0 }, n)); phone = { c, cross(u, n), u, n }; } wR = phone.out({ -2, -23, 4.6f });
        { const v3 u = norm(v3{ .05f, 1, .10f }), x = norm(v3{ 1, 0, 0 } - u * u.x); cup = { { 41, 203, 41 }, x, u, cross(x, u) }; }
        const auto foot = [](v3 heel, float az, float side) { const v3 l = { sinf(az * RAD), 0, cosf(az * RAD) }; return Frame{ heel, l, v3{ l.z, 0, -l.x } * side, { 0, 1, 0 } }; }; // x: forward, y: to the big toe, z: up
        footR = foot({ -17, 22.4f, -5 }, -24, 1); footL = foot({ 13, 22.4f, -8 }, 13, -1);
        { const v3 z = norm(v3{ -.10f, .34f, 1 }), x = norm(cross({ 0, 1, 0 }, z)); shell = { { 44, 19.5f, 32 }, x, cross(z, x), z }; }
        armR = Rope({ sR, sR + (eR - sR) * .5f + v3{ 0, -.5f, 0 }, eR, eR + (wR - eR) * .3f, eR + (wR - eR) * .68f, wR }, { 8, 7.1f, 5.5f, 5.9f, 4.7f, 3.5f }); armL = Rope({ eL + v3{ 0, 8, 0 }, eL, eL + (wL - eL) * .32f, eL + (wL - eL) * .7f, wL }, { 6, 5.6f, 6, 4.7f, 3.5f });
        roll = Rope({ { -10, 173, -22 }, { -25, 168, -11 }, { -25.5f, 167, 7 }, { -10, 171, 19 }, { 11, 179, 20 }, { 30, 189, 14 }, { 43, 197, 2 } }, { 4, 5, 5.6f, 5.8f, 5.4f, 5, 5 }); strip = Rope({ { 18, 246, -9 }, { 23, 244, 3 }, { 25.5f, 229, 10 }, { 28, 210, 10.5f }, { 36, 192, 7 } }, { 4.5f, 5, 5.4f, 5.4f, 5 });
        lock = Rope({ hc + (hR * 58 + hU * -30 + hZ * -20) * K, { 11, 256, 3 }, { 14, 245, 9 }, { 12.5f, 235, 13.5f }, { 15, 227, 17.5f } }, { 1.6f, 2.1f, 2.2f, 2.0f, .9f }); }
    v3 toBlock(v3 p) const { return p + shift; }
    static float ring(v3 q, float y, float R, float r) { const float a = sqrtf(q.x * q.x + q.z * q.z) - R, b = q.y - y; return sqrtf(a * a + b * b) - r; }
    static float box(v3 q, v3 h, float r) { const v3 d = { fabsf(q.x) - h.x + r, fabsf(q.y) - h.y + r, fabsf(q.z) - h.z + r }; const v3 m = { tmax(d.x, 0.0f), tmax(d.y, 0.0f), tmax(d.z, 0.0f) }; return len(m) + tmin(tmax(d.x, tmax(d.y, d.z)), 0.0f) - r; }

    // ---- head, in life size millimeters ---------------------------------------------------------------------------------
    static float skull(v3 q) { return ell(q, { 0, 30, -8 }, { 77, 87, 99 }); }
    static float locks(v3 q) {
        const float x = fabsf(q.x), side = q.x < 0 ? .8f : 0, sk = skull(q), e0 = (sqrtf((x / 57) * (x / 57) + ((q.y + 14) / 76) * ((q.y + 14) / 76)) - 1) * 62, e = q.z < 20 ? e0 + (20 - q.z) * 2 : e0;
        const float w = atan2f(x, q.y + 14) * 70, t = e0 / 11 + .45f * sinf(w * .15f + side); const float front = 12 * folds(t, q.x < 0 ? 31 : 32) + 1.6f * folds(t * 3.1f, 33) - 4;
        const float g = atan2f(q.x, q.y + 5), back = 6 * folds(g * 5.5f + .3f * sinf(q.z * .07f) + 40, 34) + 1.5f * folds(g * 17 + 60, 35) - 1, k = clampv((26 - q.z) / 16, 0.0f, 1.0f); float d = sk - lerpf(front, back, k) + 7 * expf(-x * x / 14) * (1 - k);
        d = smax(d, -e, 5); d = smax(d, -46 - q.y + .12f * q.z, 8);
        // rolled over the ear and drawn back
        { const v3 a = { x, q.y, q.z }; static const Rope side_({ { 61, 26, 46 }, { 75, 2, 18 }, { 71, -13, -28 }, { 38, -6, -84 } }, { 7, 15, 17, 13 }); float at = 0; v3 m, ax; const v3 to = { a.x, a.y, a.z }; float u = side_.at(to, at, m, ax); if (u < 40) { const v3 s = to - m, o = norm(cross(ax, { 0, 1, 0 })), h = cross(o, ax); u -= 5 * folds(atan2f(dot(s, h), dot(s, o)) * 1.6f + at * .8f + 20, 36) - 2; } d = smin(d, u, 5); }
        // the knot at the back
        { const v3 b = q - v3{ 0, 8, -116 }; float u = ell(b, { 0, 0, 0 }, { 42, 39, 35 }); const float a = atan2f(b.x, b.y); u -= 6 * folds(a * 1.6f + sqrtf(b.x * b.x + b.y * b.y) * .055f + 30, 37) - 2; d = smin(d, u, 4); }
        return d; }
    static float crown(v3 q) { const float a = atan2f(fabsf(q.x), q.y - 4) / 1.62f, sk = skull(q), H = 7 + 13 * powf(clampv(1 - a * a, 0.0f, 1.0f), .8f), v = (q.z - 26) * .97f + (q.y - 60) * .16f + sk * .10f; float d = smax(fabsf(v) - 4.2f, sk - H, 2); d = tmin(d, sqrtf(v * v + (sk - H) * (sk - H)) - 4.8f); return smax(d, (a - 1) * 90, 4); }
    float headAt(v3 p) const { const v3 q = head(p); if (len(q) > 210) return 1e9f; float d = features(q); d = tmin(d, locks(q)); return tmin(d, crown(q)) * K; }
    // The face again, a little rounder than the matron's and with deeper eyes, since the figure is smaller
    static float features(v3 q) {
        const v3 a = { fabsf(q.x), q.y, q.z }; float d = ell(q, { 0, 32, -8 }, { 70, 83, 96 }); d = smin(d, ell(q, { 0, -24, 27 }, { 55, 80, 59 }), 20); d = smin(d, ell(a, { 31, -34, 50 }, { 23, 28, 24 }), 20); d = smin(d, ell(q, { 0, -96, 68 }, { 14, 13, 15 }), 17); d = smin(d, ell(q, { 0, -72, 61 }, { 25, 22, 24 }), 14); d = smin(d, cone(a, { 36, -56, 26 }, { 6, -95, 66 }, 13, 12), 20); d = smin(d, ell(a, { 20, -72, 55 }, { 17, 20, 18 }), 18);
        d = smin(d, cone(a, { 7, 20, 83 }, { 46, 18, 62 }, 5, 4.2f), 9); d = smax(d, -ell(a, { 30, 1.5f, 97 }, { 23, 14, 30 }), 6);
        d = smin(d, cone(q, { 0, 22, 82 }, { 0, -37, 98 }, 5, 5.2f), 9); d = smin(d, ell(q, { 0, -40, 98.5f }, { 6.6f, 6.6f, 8 }), 5); d = smin(d, ell(a, { 8.0f, -43.5f, 88 }, { 4.4f, 5.2f, 8 }), 7); d = smax(d, -ell(a, { 5, -51, 94 }, { 2.9f, 4.2f, 5.5f }), 2); d = smax(d, -cone(q, { 0, -53, 98 }, { 0, -61, 97 }, 2.8f, 4), 4);
        static const v3 up[4] = { { 0, -67.5f, 85.5f }, { 6, -65.5f, 85.5f }, { 13.5f, -68.5f, 81.5f }, { 20, -71, 74.5f } }; static const float ur[4] = { 4.4f, 5, 4, 1.4f }; d = smin(d, line(a, up, ur, 4), 2.6f); static const v3 lo[3] = { { 0, -78.5f, 84 }, { 8.5f, -78, 82.5f }, { 18, -73, 75 } }; static const float lr[3] = { 6.2f, 5.5f, 1.6f }; d = smin(d, line(a, lo, lr, 3), 2.6f); d = smax(d, -cone(a, { 0, -90, 94 }, { 14, -88, 88 }, 10, 8), 8);
        static const v3 sl[4] = { { 0, -73, 91.5f }, { 7, -71.8f, 90.5f }, { 14.5f, -72, 84.5f }, { 21.5f, -70.4f, 76.5f } }; static const float sr[4] = { 2.6f, 2.6f, 2.3f, 1.7f }; d = smax(d, -line(a, sl, sr, 4), 1.4f);
        const v3 e = { 31, 0, 60 }; const float u = (a.x - e.x) / 16.2f, v = a.y - e.y - u * 1.2f, w = 1 - u * u, open = tmin(7.6f * w - v, v + 5.8f * w), ball = len(a - e); d = smin(d, smax(ball - 21.6f, open, .4f), 3); d = smax(d, -smax(ball - 26, 1.0f - open, .4f), .4f); d = smax(d, -cone(a, { 19, 11.5f, 83 }, { 47, 10, 73.5f }, 2.0f, 2.0f), 2); return tmin(d, ball - 16.0f); }

    // ---- hands and what they hold ---------------------------------------------------------------------------------------
    static float digit(v3 p, const v3* c, float r) { float d = 1e9f; for (int i = 0; i < 3; i++) { const float a = r * (1 - .09f * i), b = r * (1 - .09f * (i + 1)); d = smin(d, cone(p, c[i], c[i + 1], a, b), .22f); } return d; }
    static constexpr float PW = 7.4f, PH = 15, PT = 1.55f;
    static float gadget(v3 q) { // the phone itself
        const float in = box({ q.x, q.y, 0 }, { PW, PH, 9 }, 2.4f); float d = smax(in, fabsf(q.z) - PT, .55f); d = tmax(d, -tmax(in + .8f, q.z + PT - .28f)); // the glass lies a little lower than its frame
        const v3 b = q - v3{ -3.5f, 11.0f - .2f, PT }; d = smin(d, box(b, { 3.45f, 3.75f, 1.0f }, .8f), .2f); static const v2 L[3] = { { -1.55f, 1.8f }, { -1.55f, -1.8f }, { 1.6f, 0 } };
        for (v2 l : L) { const v3 k = { b.x - l.x, b.y - l.y, b.z }; const float r = sqrtf(k.x * k.x + k.y * k.y); d = tmin(d, smax(r - 1.42f, fabsf(k.z) - 1.75f, .2f)); d = tmax(d, -tmax(r - .92f, .85f - k.z)); } return d; }
    float raised(v3 p) const {
        const v3 q = phone.in(p); if (len(q) > 40) return len(q) - 32; static const v3 kn[4] = { { 1.0f, -1.6f, 4.7f }, { 2.6f, -5.0f, 5.2f }, { 2.8f, -8.4f, 5.0f }, { 1.8f, -11.6f, 4.4f } }; static const float R[4] = { 1.5f, 1.55f, 1.48f, 1.28f }, reach[4] = { 1, .9f, .9f, .75f }; const v3 w = { -2, -23, 4.6f };
        float palm = 1e9f, all = 1e9f; for (int i = 0; i < 4; i++) { const v3 k = kn[i]; palm = smin(palm, cone(q, w + v3{ -.6f - .7f * (i - 1.5f), 1.5f, 0 }, k, 2.7f, 1.95f), 2); const v3 c[4] = { k, { k.x + 5.4f * reach[i] + .6f, k.y + 2.1f, 4.3f }, { PW + R[i] * .95f, k.y + 3.3f, .4f }, { PW - 2.0f * reach[i], k.y + 3.9f, -PT - R[i] * .62f } }; all = tmin(all, digit(q, c, R[i])); }
        palm = smin(palm, ell(q, { -4.6f, -14.5f, 4.2f }, { 3.6f, 6.2f, 3 }), 2.5f); // the ball of the thumb
        const v3 th[4] = { { -5.2f, -13.5f, 3.6f }, { -PW - 1.5f, -7.5f, 1.9f }, { -PW - 1.45f, -2.4f, -.6f }, { -PW + 1.6f, 1.2f, -PT - 1.1f } }; float d = smin(smin(palm, all, 1.1f), digit(q, th, 1.95f), 1.2f); return tmin(d, gadget(q)); }
    static float cups(v3 q) { const float b = -11, r = sqrtf(q.x * q.x + q.z * q.z), y = q.y - b, w = lerpf(5.5f, 8.3f, y / 21), v = lerpf(5.5f, 8.3f, (y - 4.3f) / 21); float d = smax(r - w, fabsf(y - 10.5f) - 10.5f, .5f); d = tmin(d, ring({ q.x, y, q.z }, 20.6f, 8.2f, .85f)); d = tmin(d, smax(r - v, tmax(y - 25.3f, 12 - y), .3f)); d = tmin(d, ring({ q.x, y, q.z }, 25, 8.2f, .85f)); return smax(d, -tmax(r - 7.1f, 21.5f - y), .3f); }
    static v3 round_(float a, float r, float y) { return { cosf(a * RAD) * r, y, sinf(a * RAD) * r }; }
    float lowered(v3 p) const {
        const v3 q = cup.in(p); if (len(q) > 45) return len(q) - 36; const v3 w = cup.in(wL); static const float Y[4] = { 3.6f, .5f, -2.6f, -5.5f }, R[4] = { 1.5f, 1.55f, 1.48f, 1.28f }, F[4] = { 1, 1.06f, 1, .82f }; float palm = 1e9f, all = 1e9f;
        for (int i = 0; i < 4; i++) { const float cr = lerpf(5.5f, 8.3f, (Y[i] + 11) / 21), s = R[i] + .1f; const v3 k = round_(16, cr + 2.9f, Y[i] + .8f); palm = smin(palm, cone(q, w + v3{ .3f, -.8f * (i - 1.5f), 1.5f }, k, 2.7f, 2.0f), 2); const v3 c[4] = { k, round_(16 + 42 * F[i], cr + s + .8f, Y[i] + .5f), round_(16 + 80 * F[i], cr + s, Y[i] + .1f), round_(16 + 112 * F[i], cr + s - .25f, Y[i] - .5f) }; all = tmin(all, digit(q, c, R[i])); }
        const v3 th[4] = { { w.x - .5f, 2.2f, w.z + 5 }, round_(-52, 9.6f, 5.2f), round_(-82, 9.0f, 7.2f), round_(-108, 9.0f, 8.4f) }; palm = smin(palm, ell(q, { w.x - .8f, 1, w.z + 6 }, { 2.8f, 4, 5 }), 2.5f); return tmin(smin(smin(palm, all, 1.1f), digit(q, th, 1.9f), 1.2f), cups(q)); }

    // ---- a foot in its sandal: x forward from the heel, y toward the big toe, z up from the sole ------------------------
    static float foot(v3 q) {
        if (q.x < -12 || q.x > 50) return 20; float d = ell(q, { 5, 0, 5 }, { 6.4f, 5.4f, 6.4f }); d = smin(d, cone(q, { 8, .4f, 12.5f }, { 26, 2.4f, 3.9f }, 5.4f, 3.6f), 4); d = smin(d, cone(q, { 9, -1, 9 }, { 24, -4, 2.8f }, 5, 2.8f), 4);
        static const v3 t[5][3] = { { { 26, 3.7f, 3 }, { 32.5f, 3.9f, 2.9f }, { 36.8f, 3.4f, 2.2f } }, { { 26.5f, .4f, 3.2f }, { 33, .2f, 3.5f }, { 37.2f, -.1f, 1.7f } }, { { 26, -2.3f, 3 }, { 31.8f, -2.7f, 3.2f }, { 35.4f, -3.0f, 1.6f } }, { { 25, -4.7f, 2.7f }, { 30, -5.4f, 2.9f }, { 33.2f, -5.8f, 1.5f } }, { { 23.5f, -6.7f, 2.3f }, { 27.6f, -7.8f, 2.4f }, { 30.4f, -8.2f, 1.4f } } }; static const float r[5] = { 2.25f, 1.6f, 1.55f, 1.5f, 1.45f };
        float all = 1e9f; for (int i = 0; i < 5; i++) { float u = smin(cone(q, t[i][0], t[i][1], r[i] * 1.1f, r[i]), cone(q, t[i][1], t[i][2], r[i], r[i] * .93f), .5f); const v3 n = t[i][2] + v3{ .5f, 0, r[i] * .78f }; u = smin(u, ell(q, n, { r[i] * .62f, r[i] * .6f, .42f }), .1f); all = tmin(all, u); } d = smin(d, all, 1.1f);
        // straps: between the first two toes, over the instep, and around the ankle
        { const float skin = d; static const v3 a[4] = { { 31, 2, 1 }, { 27, 1.8f, 6.2f }, { 21, 1, 10 }, { 14, 0, 16 } }; static const float w[4] = { .9f, 1.1f, 1.3f, 1.3f }; float s = line(q, a, w, 4); const float x1 = fabsf(q.x - 22.5f + .35f * fabsf(q.y - 1)) - 1.5f, x2 = fabsf(q.x - 15.5f - .25f * fabsf(q.y)) - 1.4f; s = tmin(s, smax(skin - .75f, tmin(x1, x2), .4f)); d = tmin(d, s); }
        static const v3 so[4] = { { 4.5f, 0, 0 }, { 15, -.4f, 0 }, { 26, -1.4f, 0 }, { 32.5f, -1.2f, 0 } }; static const float sw[4] = { 6.6f, 6.4f, 8.9f, 6.9f }; const float o = line({ q.x, q.y, 0 }, so, sw, 4); return tmin(d, smax(o, fabsf(q.z + 1.2f) - 1.4f, .4f)); }
    static float scallop(v3 q) { // y up from the hinge, z out
        const float R = 13.2f, a = atan2f(q.x, q.y + 1.5f), rho = sqrtf(q.x * q.x + (q.y + 1.5f) * (q.y + 1.5f)), rib = .5f + .5f * cosf(a * 24), cx = q.x, cy = q.y - R + .5f, m = sqrtf(cx * cx + cy * cy); float edge = m - R - 1.0f * rib; edge = smax(edge, (fabsf(a) - 1.02f) * tmax(rho, 1.0f), 1.5f); const float dome = 4.6f * sqrtf(clampv(1 - (m / (R + 2)) * (m / (R + 2)), 0.0f, 1.0f)) + 1.6f * powf(rib, .7f) * clampv(rho / 16, .1f, 1.0f);
        float d = smax(edge, q.z - dome, .5f); d = smax(d, -q.z - 2.5f, .5f); return smin(d, box(q - v3{ 0, 1.6f, .4f }, { 6.2f, 2.2f, 1.9f }, .7f), .6f); }

    // ---- body and cloth -------------------------------------------------------------------------------------------------
    float goddess(v3 p) const {
        if (p.y < 20) return -1;
        float d = 1e9f; const v3 hipR = { -8, 160, 1 }, kneeR = { -14, 98, 17 }, footR_ = { -20, 38, 1 };
        // the trunk under the cloth
        const v3 bR = { -10.2f, 223, 7.5f }, bL = { 10.8f, 221.5f, 7.5f }; float b = ell(p, { 0, 225, -2 }, { 24.5f, 25, 15 }); b = smin(b, cone(p, { -26, 242, -3 }, { 27, 238, -4 }, 6.6f, 6.6f), 8); b = smin(b, tmin(ell(p, bR, { 9.3f, 9, 9 }), ell(p, bL, { 9.3f, 9, 9 })), 6); b = smin(b, ell(p, { 3, 197, -1 }, { 19.5f, 24, 13.5f }), 10); const float hips = ell(p, { 6, 167, -2 }, { 29.5f, 28, 19 }); b = smin(b, hips, 14); b = smin(b, ell(p, { 4, 178, 6 }, { 17, 17, 12 }), 10);
        const float neck = cone(p, { -.5f, 243, -4 }, hc + hU * -8 + hZ * -3, 8.2f, 6.9f); const v3 pit = { -.5f, 245.5f, 5.5f }; float skin = smin(b, neck, 7); { const v3 e1 = hc + hR * 6.6f + hU * -7 + hZ * -5, e2 = hc - hR * 6.6f + hU * -7 + hZ * -5; skin = smin(skin, tmin(cone(p, pit + v3{ 2, 0, 0 }, e1, 1.4f, 2.0f), cone(p, pit - v3{ 2, 0, 0 }, e2, 1.4f, 2.0f)), 3.5f); skin = smin(skin, tmin(cone(p, { 3, 245, 7 }, { 24, 243, 1 }, 1.2f, 1.6f), cone(p, { -4, 245.5f, 7 }, { -24, 247, 1 }, 1.2f, 1.6f)), 3.5f); }
        d = p.y > 226 ? skin : 1e9f;
        // the thin dress over it: gathered at the neckline, tied under the breast
        if (p.y > 150) { const float yb = 208.5f - .02f * p.x; const float taut = 1 - .8f * tmin(1.0f, bell(p, bR + v3{ 0, 1, 7 }, 9) + bell(p, bL + v3{ 0, 1, 7 }, 9)); const float up_ = p.y - yb, w = 3.5f + .035f * fabsf(up_); const float ga = atan2f(p.x, (p.z + 2) * 1.45f), x = ga * 19; float f = 1.75f * taut * clampv((3.1f - fabsf(ga)) * 5, 0.0f, 1.0f) * folds(x / w + .35f * wob(p.y * .06f, 51) + 30, up_ > 0 ? 52 : 53);
            const float nk = sqrtf((p.x + .5f) * (p.x + .5f) * .82f + (p.y - 248) * (p.y - 248)) - 15.5f - .8f * sinf(atan2f(p.x, 248 - p.y) * 7); // the neckline
            float c = b - 1.0f - f - (up_ > 0 ? 1.6f * expf(-powf((up_ - 5) / 4, 2)) * taut : .6f * expf(-powf((up_ + 5) / 4, 2))); c += 2.6f * expf(-powf(up_ / 1.7f, 2)); c -= .9f * expf(-powf(nk / 1.3f, 2)); if (p.z > -4) c = smax(c, -nk, .9f); c = smax(c, -29.5f - p.x + .1f * (p.y - 230), 1.2f); c = smax(c, p.y - 252, 1); d = smin(d, c, .5f);
            if (fabsf(up_) < 6) d = tmin(d, sqrtf(up_ * up_ + powf(tmax(0.0f, b - .4f), 2)) - 1.25f); // its cord
            { const v3 k = p - v3{ -21.5f, 247.5f, 4 }; d = smin(d, ell(k, { 0, 0, 0 }, { 2.3f, 2.3f, 1.8f }), .3f); } } // the pin on her shoulder
        // from the hips down: legs, and the cloth hanging between and beside them
        if (p.y < 195) {
            const float k = clampv((165 - p.y) / 140, 0.0f, 1.0f); const v3 c = { lerpf(6, 1, k), 0, lerpf(-2, -3, k) }; float s = ell({ p.x - c.x, 0, p.z - c.z }, { 0, 0, 0 }, { lerpf(28.5f, 28, k), 1e4f, lerpf(18.5f, 16.5f, k) }); s = smax(s, p.y - 170, 10); s = smin(s, hips, 10);
            const float leg = smin(cone(p, hipR, kneeR, 15.5f, 10.6f), cone(p, kneeR, footR_, 10.6f, 7), 6); s = smin(s, leg, 7); s = smin(s, cone(p, { 17, 160, 0 }, { 15, 96, 3 }, 16, 12), 8);
            const float press = tmin(1.0f, bell(p, { -12, 118, 27 }, 22) * 1.0f + bell(p, { -14, 97, 28 }, 14) + .7f * bell(p, { -17, 72, 19 }, 12) + .5f * bell(p, { 16, 130, 16 }, 16));
            // the dress underneath, standing in upright pleats down to the feet
            const float g = atan2f(p.x - c.x, (p.z - c.z) * 1.5f); { float u = s + 1.4f - 3.9f * folds(g * 4.6f + .25f * wob(p.y * .04f, 61) + 30, 62) * (1 - .6f * press) * clampv((3.1f - fabsf(g)) * 6, 0.0f, 1.0f); const float hem = 21.5f + 9 * bell({ p.x, 0, p.z }, { -23, 0, 14 }, 10) + 8 * bell({ p.x, 0, p.z }, { 16.5f, 0, 14 }, 9); u = smax(u, hem - p.y, .8f); d = tmin(d, u); }
            // the robe over it, pulled up toward the left arm
            { const v2 e = { 47 - p.x, 204 - p.y }; const float r = len(e), a = atan2f(e.y, e.x); const float f = tmin(r * .045f, 3.6f) * (1 - .82f * press) * folds(a / .078f + 1.1f * wob(r * .022f, 63) + r * .004f, 64); float u = s - 1.4f - f; const float hem = 57 - .22f * p.x + 3.5f * wob(p.x * .11f + 9, 65) + 5 * clampv(-p.z / 12, 0.0f, 1.0f); u -= 1.0f * expf(-powf((p.y - hem - 1.5f) / 1.4f, 2)); u = smax(u, hem - p.y, .7f); u = smax(u, p.y - 169 - .38f * p.x, 3); d = tmin(d, u); } }
        float at;
        // its upper edge, rolled, from the right hip across to the left arm
        { v3 m, ax; float u = roll.at(p, at, m, ax); const v3 s = p - m, o = norm(cross(ax, { 0, 1, 0 })), h = cross(o, ax); u -= 2.3f * folds(atan2f(dot(s, h), dot(s, o)) * 1.2f + at * .42f + 20, 66) - .8f; d = smin(d, u, 1.6f); }
        // robe over the left shoulder and arm, and the end of it falling from the forearm
        { float u = smin(cone(p, sL + v3{ -1, 0, 0 }, eL, 9.4f, 9.2f, &at), cone(p, { 20, 243, -5 }, sL, 6, 8.6f), 6); u -= 1.9f * folds((p.y + .95f * (p.x - 35) - .35f * p.z) / 6.8f + .7f * wob(p.z * .07f + p.y * .02f, 67) + 19, 68) * clampv(at * 3, .7f, 1.0f) - .7f; const v3 end = eL + (wL - eL) * .50f, ax = norm(wL - eL); float v = cone(p, eL, end, 9.4f, 8.2f); v -= 1.8f * folds((dot(p - eL, ax) + .5f * (p.y - 195)) / 4.8f + 9, 69) - .7f; v = smax(v, dot(p - end, ax), 1); d = smin(d, smin(u, v, 3), 1.5f); }
        { v3 m, ax; float u = strip.at(p, at, m, ax); u -= 2.1f * folds((p.x - m.x + .3f * (p.z - m.z)) / 3.6f + 20.5f, 70) - .7f; d = smin(d, u, 2); }
        if (p.y < 206) { // gathered over the forearm, wider the deeper it hangs; every pleat ends in its own corner
            const float y = p.y, k = clampv((194 - y) / 130, 0.0f, 1.0f), cx = 46.5f - 1.5f * k, x = (p.x - cx) * .72f + (p.z - 3) * .69f, wide = 3.5f + 2.5f * k; const auto hem = [&](float low, float tall, float w, int s) { const float g = x / w + 40, f = g - floorf(g); const int n = (int)floorf(g); const float tip = low + 9 * hash(n, s), top = low + tall * (.7f + .7f * hash(f < .5f ? n : n + 1, s + 3)); return lerpf(tip, top, fabsf(f - .5f) * 2); };
            float c = box({ p.x - cx, y - 128, p.z - 3 }, { 7.2f + 4 * k, 70, 11 + 3 * k }, 6.5f); c -= (2.4f + 1.6f * k) * folds(x / wide + .5f * wob(y * .022f, 71) + 20, 72) - 1.2f; c = smax(c, hem(68, 15, 9, 74) - y, .8f); d = smin(d, c, 1.6f);
            float e = box({ p.x - cx + 3.5f, y - 110, p.z + 2 }, { 7.5f + 3 * k, 86, 10 + 2 * k }, 6) - (2 + 1.3f * k) * folds(x / (wide * .85f) + .4f * wob(y * .03f, 75) + 40, 73) + 1; e = smax(e, hem(37, 13, 7.5f, 76) - y, .8f); d = smin(d, e, 1); }
        // bare arms, and a lock of hair that has come loose
        { float u = smin(len(p - sR - v3{ 1, 0, 0 }) - 8.7f, armR.at(p), 4); u = smin(u, len(p - eR - norm(eR - (sR + wR) * .5f) * 1.6f) - 4.3f, 2.5f); d = smin(d, u, 1.0f); } d = smin(d, armL.at(p), .6f); { v3 m, ax; float u = lock.at(p, at, m, ax); const v3 s = p - m; u -= 1.15f * folds((s.x + .4f * s.z) / 1.9f + .45f * sinf(at * 3.4f) + 20.5f, 77) - .45f; d = smin(d, u, .5f); }
        d = smin(d, raised(p), 1.2f); d = smin(d, lowered(p), 1.0f); d = tmin(d, headAt(p)); d = tmin(d, tmin(foot(footR.in(p)), foot(footL.in(p)))); return tmin(d, scallop(shell.in(p))); }
    float want(v3 p) const override { return goddess(p - shift); }
};
