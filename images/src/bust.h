// bust.h - the head. Sculpted as a distance field, turned into a mesh when the game starts.
// Each point also gets how deep it lies in a crease, which is where the ink collects.
#pragma once
#include "base.h"
#include <windows.h>

struct MV { vec3 p, n; float cave, pad; };
struct Mesh { std::vector<MV> v; std::vector<u32> ix; };

struct Bust {
    bool shut = false;
    static float sm(float a, float b, float k) { float h = tmax(k - fabsf(a - b), 0.0f) / k; return tmin(a, b) - h * h * k * 0.25f; }
    static float cut(float a, float b, float k) { return -sm(-a, b, k); }
    static float ell(vec3 p, vec3 c, vec3 r) { p = p - c; vec3 a = V(p.x / r.x, p.y / r.y, p.z / r.z), b = V(a.x / r.x, a.y / r.y, a.z / r.z); float k0 = len(a), k1 = len(b); return k1 < 1e-6f ? -tmin(r.x, tmin(r.y, r.z)) : k0 * (k0 - 1) / k1; }
    static float cap(vec3 p, vec3 a, vec3 b, float ra, float rb) { vec3 q = p - a, d = b - a; float h = clampf(dot(q, d) / dot(d, d), 0, 1); return len(q - d * h) - lerpf(ra, rb, h); }
    static float ball(vec3 p, vec3 c, float r) { return len(p - c) - r; }

    float operator()(vec3 p) const {
        const float sx = p.x; p.x = fabsf(p.x);
        float d = ell(p, V(0, 0.34f, -0.10f), V(0.72f, 0.74f, 0.86f));
        d = sm(d, ell(p, V(0, -0.30f, 0.16f), V(0.52f, 0.70f, 0.58f)), 0.22f);
        d = sm(d, ell(p, V(0, -0.815f, 0.505f), V(0.21f, 0.13f, 0.15f)), 0.20f);
        d = sm(d, cap(p, V(0.36f, -0.58f, 0.10f), V(0.12f, -0.82f, 0.44f), 0.15f, 0.12f), 0.18f);
        d = sm(d, ell(p, V(0.40f, -0.32f, 0.20f), V(0.18f, 0.32f, 0.30f)), 0.16f);
        d = sm(d, ell(p, V(0.41f, -0.09f, 0.50f), V(0.17f, 0.10f, 0.18f)), 0.10f);
        d = cut(d, ball(p, V(0.86f, 0.22f, 0.52f), 0.24f), 0.14f);
        d = cut(d, ball(p, V(0.56f, -0.36f, 0.62f), 0.13f), 0.16f);
        // eyes: hollow, brow, ball, lids
        d = cut(d, ell(p, V(0.26f, 0.02f, 0.80f), V(0.17f, 0.12f, 0.16f)), 0.09f);
        d = sm(d, cap(p, V(0.07f, 0.135f, 0.77f), V(0.40f, 0.20f, 0.58f), 0.055f, 0.045f), 0.07f);
        const vec3 e = V(0.255f, 0.02f, 0.575f); vec3 q = p - e; float r = len(q);
        d = tmin(d, r - 0.145f);
        float slope = q.y + (q.x) * 0.10f, up = shut ? -0.042f : 0.040f, lo = shut ? -0.050f : -0.060f;
        d = sm(d, tmax(r - 0.170f, up - slope), 0.030f); d = sm(d, tmax(r - 0.168f, slope - lo), 0.030f);
        d = cut(d, cap(p, V(0.14f, -0.12f, 0.80f), V(0.34f, -0.13f, 0.71f), 0.012f, 0.012f), 0.045f);
        d = cut(d, cap(p, V(0.12f, 0.085f, 0.80f), V(0.38f, 0.115f, 0.70f), 0.008f, 0.010f), 0.030f);
        // crow's feet
        for (int i = 0; i < 3; i++) d = cut(d, cap(p, V(0.455f, 0.03f - 0.035f * i, 0.575f), V(0.59f, 0.10f - 0.075f * i, 0.45f), 0.008f, 0.003f), 0.025f);
        // nose
        d = sm(d, cap(p, V(0, 0.10f, 0.74f), V(0, -0.21f, 0.98f), 0.048f, 0.078f), 0.055f);
        d = sm(d, ball(p, V(0.088f, -0.245f, 0.875f), 0.062f), 0.030f);
        d = cut(d, ell(p, V(0.050f, -0.310f, 0.915f), V(0.030f, 0.030f, 0.042f)), 0.018f);
        d = cut(d, cap(p, V(0.150f, -0.19f, 0.84f), V(0.165f, -0.27f, 0.81f), 0.012f, 0.014f), 0.03f);
        // mouth
        d = sm(d, ell(p, V(0, -0.49f, 0.60f), V(0.26f, 0.19f, 0.17f)), 0.10f);
        d = sm(d, cap(p, V(0.03f, -0.452f, 0.775f), V(0.185f, -0.487f, 0.675f), 0.030f, 0.014f), 0.030f);
        d = sm(d, cap(p, V(0, -0.548f, 0.765f), V(0.150f, -0.525f, 0.680f), 0.040f, 0.018f), 0.030f);
        d = cut(d, cap(p, V(0, -0.497f, 0.830f), V(0.225f, -0.515f, 0.672f), 0.013f, 0.010f), 0.018f);
        d = cut(d, cap(p, V(0, -0.325f, 0.835f), V(0, -0.420f, 0.815f), 0.013f, 0.018f), 0.025f);
        d = cut(d, cap(p, V(0, -0.655f, 0.755f), V(0.14f, -0.645f, 0.690f), 0.022f, 0.012f), 0.060f);
        // the folds an old face has
        d = cut(d, cap(p, V(0.150f, -0.235f, 0.800f), V(0.290f, -0.500f, 0.655f), 0.014f, 0.012f), 0.045f);
        d = cut(d, cap(p, V(0.290f, -0.540f, 0.640f), V(0.250f, -0.730f, 0.590f), 0.010f, 0.006f), 0.040f);
        d = cut(d, cap(p, V(0.400f, -0.230f, 0.620f), V(0.405f, -0.560f, 0.440f), 0.012f, 0.006f), 0.045f);
        d = cut(d, cap(p, V(0.045f, 0.105f, 0.830f), V(0.060f, 0.270f, 0.770f), 0.011f, 0.005f), 0.030f);
        if (p.y > 0.25f && p.y < 0.75f && p.z > 0.2f) for (int i = 0; i < 3; i++) { float y = p.y - (0.355f + 0.095f * i) - 0.018f * sinf(sx * (7 + i) + i * 2.0f), w = smooth(0.46f - 0.06f * i, 0.22f, p.x); d += 0.017f * w * expf(-y * y / (0.013f * 0.013f)); }
        // ears
        vec3 a = p - V(0.700f, -0.03f, -0.05f); a = rotv(a, V(1, 0, 0), 0.20f); a = rotv(a, V(0, 1, 0), 0.30f);
        float ear = sm(ell(a, V(0, 0.055f, -0.01f), V(0.050f, 0.135f, 0.115f)), ell(a, V(0, -0.110f, 0.030f), V(0.045f, 0.085f, 0.060f)), 0.07f); ear = cut(ear, ell(a, V(0.050f, 0.050f, 0.002f), V(0.038f, 0.098f, 0.074f)), 0.02f); ear = cut(ear, ball(a, V(0.050f, -0.040f, 0.035f), 0.035f), 0.02f);
        ear = sm(ear, cap(a, V(0.012f, 0.105f, -0.015f), V(0.020f, -0.010f, -0.035f), 0.014f, 0.018f), 0.02f); d = sm(d, ear, 0.045f);
        return d;
    }
    vec3 grad(vec3 p, float e) const { const Bust& f = *this; return norm(V(f(p + V(e, 0, 0)) - f(p - V(e, 0, 0)), f(p + V(0, e, 0)) - f(p - V(0, e, 0)), f(p + V(0, 0, e)) - f(p - V(0, 0, e)))); }

    // the same work on four threads
    template<class F> static void spread(int n, F f) { struct J { F* f; volatile LONG next; int n; } j = { &f, 0, n }; HANDLE t[4]; auto go = [](LPVOID p) -> DWORD { J& j = *(J*)p; for (;;) { int i = (int)InterlockedIncrement(&j.next) - 1; if (i >= j.n) return 0; (*j.f)(i); } }; for (HANDLE& h : t) h = CreateThread(0, 0, go, &j, 0, 0); WaitForMultipleObjects(4, t, TRUE, INFINITE); for (HANDLE h : t) CloseHandle(h); }
    // surface nets, only where the surface can be
    void build(Mesh& m) const {
        const Bust& f = *this; const float h = 0.0140f; const vec3 o = V(-0.95f, -1.12f, -1.08f); const int B = 8, bx = 17, by = 21, bz = 20, X = bx * B, Y = by * B, Z = bz * B; const float skip = h * B * 0.87f + 0.06f;
        std::vector<float> g((size_t)X * Y * Z); auto id = [&](int x, int y, int z) { return ((size_t)z * Y + y) * X + x; };
        spread(bz, [&](int k) { for (int j = 0; j < by; j++) for (int i = 0; i < bx; i++) {
            float c = f(o + V((i + 0.5f) * B * h, (j + 0.5f) * B * h, (k + 0.5f) * B * h)); bool far1 = fabsf(c) > skip;
            for (int z = k * B; z < (k + 1) * B; z++) for (int y = j * B; y < (j + 1) * B; y++) for (int x = i * B; x < (i + 1) * B; x++) g[id(x, y, z)] = far1 ? c : f(o + V(x * h, y * h, z * h));
        } });
        std::vector<int> at(g.size(), -1);
        for (int z = 0; z < Z - 1; z++) for (int y = 0; y < Y - 1; y++) for (int x = 0; x < X - 1; x++) {
            float c[8]; int s = 0; for (int i = 0; i < 8; i++) { c[i] = g[id(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2))]; s |= (c[i] < 0) << i; } if (s == 0 || s == 255) continue;
            vec3 a = V(0, 0, 0); int n = 0; for (int i = 0; i < 8; i++) for (int b = 0; b < 3; b++) { int j = i | 1 << b; if (j == i || ((s >> i ^ s >> j) & 1) == 0) continue; float t = c[i] / (c[i] - c[j]); vec3 p = V((float)(i & 1), (float)(i >> 1 & 1), (float)(i >> 2)); (b == 0 ? p.x : b == 1 ? p.y : p.z) += t; a = a + p; n++; }
            a = a * (1.0f / n); MV v; v.p = o + (V((float)x, (float)y, (float)z) + a) * h; v.n = V(0, 1, 0); v.cave = 0; v.pad = shut ? 0.0f : 1.0f; at[id(x, y, z)] = (int)m.v.size(); m.v.push_back(v);
        }
        const int part = 2000; spread((int)m.v.size() / part + 1, [&](int k) { for (size_t i = (size_t)k * part; i < m.v.size() && i < (size_t)(k + 1) * part; i++) { MV& v = m.v[i]; v.n = grad(v.p, 0.009f); v.cave = 1 - 0.5f * (clampf(f(v.p + v.n * 0.05f) / 0.05f, 0, 1) + clampf(f(v.p + v.n * 0.14f) / 0.14f, 0, 1)); } });
        for (int z = 1; z < Z - 1; z++) for (int y = 1; y < Y - 1; y++) for (int x = 1; x < X - 1; x++) for (int b = 0; b < 3; b++) {
            int d[3] = { b == 0, b == 1, b == 2 }; if ((g[id(x, y, z)] < 0) == (g[id(x + d[0], y + d[1], z + d[2])] < 0)) continue; int u[3] = { b == 1, b == 2, b == 0 }, w[3] = { b == 2, b == 0, b == 1 };
            int q[4] = { at[id(x, y, z)], at[id(x - u[0], y - u[1], z - u[2])], at[id(x - u[0] - w[0], y - u[1] - w[1], z - u[2] - w[2])], at[id(x - w[0], y - w[1], z - w[2])] }; if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[3] < 0) continue;
            u32 t[6] = { (u32)q[0], (u32)q[1], (u32)q[2], (u32)q[0], (u32)q[2], (u32)q[3] }; m.ix.insert(m.ix.end(), t, t + 6);
        }
    }
};
