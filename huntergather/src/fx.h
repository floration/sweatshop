// fx.h - paints the small pictures behind the moving water, the shine and the twinkles, once at the start (see shaders\fx.glsl). All of them repeat without a seam where they need to.
#pragma once
#include "base.h"

struct FxPaint {
    static const int N = 256, LAYERS = 5; std::vector<std::vector<u8>> L; u32 seed = 77;
    static u8 b8(float x) { return (u8)(clampf(x, 0, 1) * 255 + 0.5f); }
    void put(int l, int x, int y, float r, float g, float b, float a) { u8* p = &L[l][((size_t)y * N + x) * 4]; p[0] = b8(r); p[1] = b8(g); p[2] = b8(b); p[3] = b8(a); }
    // value noise that repeats after "cells" steps
    static float cell(int x, int y, int cells, u32 s) { x = ((x % cells) + cells) % cells; y = ((y % cells) + cells) % cells; u32 n = (u32)x * 374761393u + (u32)y * 668265263u + s * 2246822519u; n = (n ^ n >> 13) * 1274126177u; return ((n ^ n >> 16) & 0xffffff) / 16777216.0f; }
    static float noise(float u, float v, int cells, u32 s) { u *= cells; v *= cells; const int x = (int)floorf(u), y = (int)floorf(v); float a = u - x, b = v - y; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); return lerpf(lerpf(cell(x, y, cells, s), cell(x + 1, y, cells, s), a), lerpf(cell(x, y + 1, cells, s), cell(x + 1, y + 1, cells, s), a), b); }
    // the nearest and second nearest of scattered points, repeating
    static void near2(float u, float v, int cells, u32 s, float& a, float& b) { u *= cells; v *= cells; const int x = (int)floorf(u), y = (int)floorf(v); a = b = 9; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) { const float dx = x + i + cell(x + i, y + j, cells, s) - u, dy = y + j + cell(x + i, y + j, cells, s + 9) - v, d = sqrtf(dx * dx + dy * dy); if (d < a) { b = a; a = d; } else if (d < b) b = d; } }
    // a soft window or cloud on a ball. x, y: -1 to 1
    static float pane(float x, float y, float cx, float cy, float hx, float hy, float soft) { return smooth(hx + soft, hx, fabsf(x - cx)) * smooth(hy + soft, hy, fabsf(y - cy)); }
    void paint() {
        L.assign(LAYERS, std::vector<u8>((size_t)N * N * 4)); struct Wave { int x, y; float a, p; }; std::vector<Wave> w; for (int k = 0; k < 30; k++) { const int m = 1 + k / 4; Wave q = { rndIn(-m, m), rndIn(-m, m), 0, rnd01(seed) * 2 * PI }; if (!q.x && !q.y) q.x = m; q.a = 1 / powf(hypotf((float)q.x, (float)q.y), 1.25f); w.push_back(q); }
        std::vector<vec3> h((size_t)N * N); float most = 0, top = 0; for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { vec3 s = V(0, 0, 0); for (auto& q : w) { const float f = 2 * PI * (q.x * x + q.y * y) / N + q.p; s.x += q.a * q.x * cosf(f); s.y += q.a * q.y * cosf(f); s.z += q.a * sinf(f); } h[y * N + x] = s; most = tmax(most, tmax(fabsf(s.x), fabsf(s.y))); top = tmax(top, fabsf(s.z)); }
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            const float u = (x + 0.5f) / N, v = (y + 0.5f) / N; const vec3 s = h[y * N + x]; float a, b; near2(u, v, 22, 5, a, b); put(0, x, y, s.x / most * 0.5f + 0.5f, s.y / most * 0.5f + 0.5f, s.z / top * 0.5f + 0.5f, smooth(0.62f, 0.05f, a));
            const float wu = u + 0.035f * s.x / most, wv = v + 0.035f * s.y / most; near2(wu, wv, 7, 21, a, b); const float net = powf(1 - smooth(0.0f, 0.50f, b - a), 1.5f) * (0.45f + 0.75f * noise(u, v, 6, 50)); const float cl = noise(u, v, 4, 1) * 0.52f + noise(u, v, 9, 2) * 0.28f + noise(u, v, 19, 3) * 0.20f; float a2, b2; near2(wu, wv, 15, 33, a2, b2); float a3, b3; near2(wu, wv, 31, 34, a3, b3); const float grain = noise(u, v, 64, 4);
            put(1, x, y, net, cl, 0.65f * smooth(0.45f, 0.0f, b2 - a2) + 0.45f * smooth(0.5f, 0.0f, b3 - a3), grain);
            // two balls: what is around them, painted once. Bright on top, a line at the horizon, warm ground
            const float X = u * 2 - 1, Y = 1 - v * 2, wob = (noise(u, v, 6, 8) - 0.5f) * 0.10f, r2 = X * X + Y * Y; { const float s1 = smooth(-0.05f, 0.9f, Y); vec3 c = mix(V(0.80f, 0.93f, 1.0f), V(0.36f, 0.62f, 0.93f), s1); const float puff_ = smooth(0.48f, 0.62f, noise(u, v, 5, 11) * 0.6f + noise(u, v, 11, 12) * 0.4f) * smooth(0.02f, 0.25f, Y); c = mix(c, V(1, 1, 1), puff_ * 0.85f); const float hill = -0.04f + 0.10f * sinf(X * 5 + 1) * 0.5f + wob; const vec3 land = mix(V(0.34f, 0.48f, 0.22f), V(0.58f, 0.52f, 0.36f), smooth(-0.1f, -0.8f, Y)); c = mix(c, land, smooth(hill + 0.05f, hill - 0.05f, Y)); c = mix(c, V(1, 1, 0.95f), pane(X, Y, -0.36f, 0.50f, 0.13f, 0.13f, 0.10f)); c = c * (1 - 0.35f * smooth(0.75f, 1.0f, r2)); put(2, x, y, c.x, c.y, c.z, 1); }
            { vec3 c = mix(V(0.40f, 0.30f, 0.22f), V(0.62f, 0.50f, 0.38f), smooth(-0.3f, 0.9f, Y + wob)); c = mix(c, V(0.24f, 0.16f, 0.11f), smooth(-0.10f, -0.7f, Y + wob)); for (int k = 0; k < 3; k++) { const float cx = -0.52f + 0.52f * k; float p = pane(X + 0.10f * Y * (k - 1), Y, cx, 0.34f, 0.13f, 0.30f, 0.03f); p *= 1 - 0.75f * pane(X, Y, cx, 0.34f, 0.012f, 0.4f, 0.012f) - 0.0f; p *= 1 - 0.75f * pane(X, Y, cx, 0.36f, 0.3f, 0.012f, 0.012f); c = mix(c, V(1.0f, 0.97f, 0.88f), p); } c = mix(c, V(1.0f, 0.80f, 0.50f), pane(X, Y, 0.30f, -0.42f, 0.30f, 0.02f, 0.10f) * 0.5f); c = c * (1 - 0.35f * smooth(0.75f, 1.0f, r2)); put(3, x, y, c.x, c.y, c.z, 1); }
            // the twinkle grows, has long arms, turns into eight arms and fades to a dot
            const int fx_ = x >= N / 2, fy = y >= N / 2, f = fy * 2 + fx_; const float qx = ((x % (N / 2)) + 0.5f) / (N / 4) - 1, qy = ((y % (N / 2)) + 0.5f) / (N / 4) - 1, R = sqrtf(qx * qx + qy * qy), dx = (qx + qy) * 0.7071f, dy = (qx - qy) * 0.7071f; static const float ARM[4] = { 0.55f, 0.95f, 0.80f, 0.40f }, DIA[4] = { 0.0f, 0.0f, 0.55f, 0.0f }; auto star = [&](float p, float q, float len) { return len > 0 ? smooth(1.0f, 0.55f, (sqrtf(fabsf(p)) + sqrtf(fabsf(q))) / sqrtf(len)) : 0.0f; }; float g = tmax(star(qx, qy, ARM[f]), star(dx, dy, DIA[f])); g = tmax(g, 0.45f * smooth(0.45f, 0.0f, R)); g *= smooth(1.0f, 0.85f, tmax(fabsf(qx), fabsf(qy))); put(4, x, y, g, g, g, g);
        }
    }
    int rndIn(int a, int b) { return a + (int)(rnd01(seed) * (b - a + 1)); }
};
