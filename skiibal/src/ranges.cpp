// ranges.cpp - raises, erodes and surveys the mountains on the horizon. See ranges.h.
#include "ranges.h"
#include <chrono>
#include <thread>
#include <math.h>
#include <string.h>

extern "C" __declspec(dllimport) void* __stdcall GetCurrentThread(void);
extern "C" __declspec(dllimport) int __stdcall SetThreadPriority(void*, int);

namespace {

const float PI_ = 3.14159265f;
const int N = 2048; const float SIZE = 48000.0f, CELL = SIZE / N;   // the map: metres, you in the middle at height 0, +z down the mountain
const float LAKE = -792.0f;

template <class F> void overRows(int rows, F fn) {
    std::atomic<int> next{ 0 }; std::vector<std::thread> pool; int n = (int)std::thread::hardware_concurrency() / 2; n = n < 1 ? 1 : n > 10 ? 10 : n;
    for (int i = 0; i < n; i++) pool.emplace_back([&] { SetThreadPriority(GetCurrentThread(), -1); for (int r = next++; r < rows; r = next++) fn(r); });
    for (auto& t : pool) t.join();
}
inline uint32_t hash(int x, int y, uint32_t s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2654435769u; return h ^ (h >> 15); }
inline float h01(int x, int y, uint32_t s) { return (hash(x, y, s) >> 8) * (1.0f / 16777216.0f); }
inline float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
inline float smooth(float a, float b, float x) { float t = clamp01((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float corner(int x, int y, uint32_t s, float dx, float dy) {
    static const float G[8][2] = { { 1, 0 }, { 0.7071f, 0.7071f }, { 0, 1 }, { -0.7071f, 0.7071f }, { -1, 0 }, { -0.7071f, -0.7071f }, { 0, -1 }, { 0.7071f, -0.7071f } };
    const float* g = G[hash(x, y, s) >> 29]; return g[0] * dx + g[1] * dy;
}
float noise(float x, float y, uint32_t s) {   // gradient noise, about -1..1
    float fx = floorf(x), fy = floorf(y); int xi = (int)fx, yi = (int)fy; fx = x - fx; fy = y - fy;
    float u = fx * fx * fx * (fx * (fx * 6 - 15) + 10), v = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    float a = corner(xi, yi, s, fx, fy), b = corner(xi + 1, yi, s, fx - 1, fy), c = corner(xi, yi + 1, s, fx, fy - 1), d = corner(xi + 1, yi + 1, s, fx - 1, fy - 1);
    return ((a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v) * 1.45f;
}
float valleyAxis(float x, float z) { return fabsf(x - 900 * sinf(z / 3500)); }
// a wide valley runs away from you, winding, with a lake in it; walls of peaks either side; more ranges across its far end
float raise(float x, float z) {
    float ax = valleyAxis(x, z), r = sqrtf(x * x + z * z);
    float m = 1 - (1 - smooth(1300, 6500, ax)) * (1 - smooth(12500, 19000, z)) * (1 - smooth(2500, 8000, -z)); m *= smooth(1800, 6000, r);
    float px = x + 950 * noise(x / 5200, z / 5200, 1), pz = z + 950 * noise(x / 5200, z / 5200, 2), f = 1 / 6600.0f, a = 0.56f, w = 1, sum = 0;
    for (int o = 0; o < 9; o++) {   // ridged: every octave is sharp, and only grows on what's already high
        float n = 1 - fabsf(noise(px * f, pz * f, 10 + o)) * 1.5f; n = n < 0 ? 0 : n * n * w; w = clamp01(n * 1.9f); sum += n * a; a *= 0.43f;
        float q = px * 0.80f - pz * 0.60f; pz = px * 0.60f + pz * 0.80f; px = q; f *= 2.03f;
    }
    float big = 0.80f + 0.55f * noise(x / 9000, z / 9000, 5), hills = 150 * (0.5f + 0.5f * noise(x / 1300, z / 1300, 6)) + 45 * noise(x / 420, z / 420, 7);
    float h = -822 + 300 * smooth(400, 5000, ax) + hills * smooth(500, 2600, ax) + 34 * noise(x / 1500, z / 1500, 8) + 80 * smooth(9500, 12500, z) + 80 * (1 - smooth(2400, 4000, z));
    return h + m * (3400 * big * (1 + 0.45f * smooth(11000, 19000, z)) * sum + 150);   // the ones across the end are giants, or they'd look small from here
}
// rain: each drop runs downhill, digging where it's fast and dropping silt where it slows, which is what cuts gullies and leaves sharp ridges
void erode(std::vector<float>& h) {
    const int R = 2, DROPS = 550000, LIFE = 44; struct B { int o; float w; } br[25]; int nb = 0; float tot = 0;
    for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) { float w = R + 0.6f - sqrtf((float)(x * x + y * y)); if (w > 0) { br[nb].o = y * N + x; br[nb++].w = w; tot += w; } }
    for (int i = 0; i < nb; i++) br[i].w /= tot;
    for (float& v : h) v /= CELL;   // work in cells, so a slope of 1 is 45 degrees
    uint32_t s = 12345; auto rnd = [&] { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.0f / 16777216.0f); };
    for (int d = 0; d < DROPS; d++) {
        float x = 4 + rnd() * (N - 9), y = 4 + rnd() * (N - 9), dx = 0, dy = 0, speed = 1, water = 1, silt = 0;
        for (int i = 0; i < LIFE; i++) {
            int xi = (int)x, yi = (int)y, k = yi * N + xi; float fx = x - xi, fy = y - yi, a = h[k], b = h[k + 1], c = h[k + N], e = h[k + N + 1];
            float gx = (b - a) * (1 - fy) + (e - c) * fy, gy = (c - a) * (1 - fx) + (e - b) * fx, was = (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + e * fx) * fy;
            dx = dx * 0.08f - gx * 0.92f; dy = dy * 0.08f - gy * 0.92f; float l = sqrtf(dx * dx + dy * dy); if (l < 1e-5f) break; dx /= l; dy /= l; x += dx; y += dy;
            if (x < 4 || y < 4 || x > N - 6 || y > N - 6) break;
            int xj = (int)x, yj = (int)y, q = yj * N + xj; float ux = x - xj, uy = y - yj, now = (h[q] * (1 - ux) + h[q + 1] * ux) * (1 - uy) + (h[q + N] * (1 - ux) + h[q + N + 1] * ux) * uy, dh = now - was;
            float cap = -dh * speed * water * 1.6f; if (cap < 0.004f) cap = 0.004f;
            if (silt > cap || dh > 0) { float drop = dh > 0 ? (dh < silt ? dh : silt) : (silt - cap) * 0.25f; silt -= drop; h[k] += drop * (1 - fx) * (1 - fy); h[k + 1] += drop * fx * (1 - fy); h[k + N] += drop * (1 - fx) * fy; h[k + N + 1] += drop * fx * fy; }
            else { float dig = (cap - silt) * 0.28f; if (dig > -dh) dig = -dh; for (int j = 0; j < nb; j++) h[k + br[j].o] -= dig * br[j].w; silt += dig; }
            float sp = speed * speed - dh * 1.5f; speed = sp < 0.05f ? 0.22f : sp > 9 ? 3 : sqrtf(sp); water *= 0.985f;
        }
    }
    for (float& v : h) v *= CELL;
}

void survey(RangeMap* job) {
    std::vector<float> h((size_t)N * N), low, tmp((size_t)N * N);
    overRows(N, [&](int y) { for (int x = 0; x < N; x++) h[(size_t)y * N + x] = raise((x - N / 2) * CELL, (y - N / 2) * CELL); });
    erode(h);
    for (float& v : h) if (v < LAKE) v = LAKE;
    // the same land, blurred: whatever sticks out of it is a ridge, whatever lies under it is a sheltered gully
    low = h; for (int pass = 0; pass < 2; pass++) for (int dir = 0; dir < 2; dir++) {
        overRows(N, [&](int a) { const int R = 6; for (int b = 0; b < N; b++) { float t = 0; for (int k = -R; k <= R; k += 2) { int c = b + k; c = c < 0 ? 0 : c >= N ? N - 1 : c; t += dir ? low[(size_t)c * N + a] : low[(size_t)a * N + c]; } (dir ? tmp[(size_t)b * N + a] : tmp[(size_t)a * N + b]) = t / (R + 1); } });
        low.swap(tmp); }
    auto at = [&](const std::vector<float>& m, float x, float z) {
        float gx = x / CELL + N / 2, gz = z / CELL + N / 2; gx = gx < 1 ? 1 : gx > N - 3 ? N - 3 : gx; gz = gz < 1 ? 1 : gz > N - 3 ? N - 3 : gz; int xi = (int)gx, zi = (int)gz; float fx = gx - xi, fz = gz - zi; const float* p = &m[(size_t)zi * N + xi];
        return (p[0] * (1 - fx) + p[1] * fx) * (1 - fz) + (p[N] * (1 - fx) + p[N + 1] * fx) * fz; };
    std::vector<uint8_t> px((size_t)PAN_W * PAN_H * 4 * PAN_LAYERS, 0);
    auto b8 = [](float v) { return (uint8_t)(clamp01(v) * 255 + 0.5f); };
    overRows(PAN_W, [&](int col) {   // one direction at a time, walking outwards: whatever rises above everything nearer is seen
        float az = ((col + 0.5f) / PAN_W - 0.5f) * 2 * PI_, sx = sinf(az), sz = cosf(az); int cur = 0;
        for (float r = 300; r < SIZE * 0.5f - 200 && cur < PAN_H; r += (r * 0.0012f > 5 ? r * 0.0012f : 5)) {
            float x = sx * r, z = sz * r, y = at(h, x, z), row = (atan2f(y, r) * 180 / PI_ - PAN_LO) / (PAN_HI - PAN_LO) * PAN_H; if (row <= cur) continue;
            const float E = CELL * 0.8f; float nx = at(h, x - E, z) - at(h, x + E, z), nz = at(h, x, z - E) - at(h, x, z + E), ny = 2 * E, l = sqrtf(nx * nx + ny * ny + nz * nz); nx /= l; ny /= l; nz /= l;
            float n1 = noise(x / 170, z / 170, 21), n2 = noise(x / 58, z / 58, 22), open = clamp01(0.60f + (y - at(low, x, z)) / 105);
            bool lake = y < LAKE + 0.5f; float snow = smooth(0.43f, 0.58f, ny + 0.09f * n1 + 0.06f * n2 - (open - 0.6f) * 0.30f + 0.10f * smooth(200, 1600, y));   // steep faces are bare; gullies keep their snow
            float line = -60 + 190 * noise(x / 1900, z / 1900, 23) + 70 * n1, wood = lake ? 0 : (1 - smooth(line - 70, line + 50, y)) * smooth(0.50f, 0.66f, ny + 0.05f * n2) * smooth(-0.42f, -0.18f, noise(x / 520, z / 520, 24) + 0.3f * n1);
            float speck = h01((int)floorf(x / 19), (int)floorf(z / 19), 25), tone = clamp01(wood > 0.5f ? 0.25f + 0.65f * speck : 0.5f + 0.22f * sinf(y / 34 + n1 * 2.2f) + 0.22f * n2);   // rock in bands; trees one by one
            wood *= speck < 0.05f ? 0.75f : 1.0f;   // gaps
            float light = !lake && y < -640 && r > 2300 && r < 10500 && z > 0 && noise(x / 800, z / 800, 26) > 0.12f && h01((int)floorf(x / 15), (int)floorf(z / 15), 27) < 0.035f ? 0.6f + 0.4f * speck : 0.0f;   // villages round the lake
            uint8_t a[3][4] = { { b8(nx * 0.5f + 0.5f), b8(ny * 0.5f + 0.5f), b8(nz * 0.5f + 0.5f), b8(lake ? 1 : snow) }, { b8(1 - expf(-r / 23000)), b8((y + 822) / 3600), b8(open), 255 }, { b8(light), b8(wood), b8(tone), b8(lake ? 1.0f : 0.0f) } };
            int to = (int)row; auto put = [&](int rw, uint8_t cover) { for (int L = 0; L < PAN_LAYERS; L++) { uint8_t* o = &px[(((size_t)L * PAN_H + rw) * PAN_W + col) * 4]; memcpy(o, a[L], 4); if (L == 1) o[3] = cover; } };
            for (; cur < to && cur < PAN_H; cur++) put(cur, 255);
            if (cur < PAN_H) put(cur, b8(row - to));   // the skyline, softened
        }
        // over the skyline: keep the last pixel's meaning, uncovered, so filtering doesn't pull in black
        for (int rw = cur + 1; rw < PAN_H && rw < cur + 3; rw++) if (cur < PAN_H) for (int L = 0; L < PAN_LAYERS; L++) { uint8_t* o = &px[(((size_t)L * PAN_H + rw) * PAN_W + col) * 4]; memcpy(o, &px[(((size_t)L * PAN_H + cur) * PAN_W + col) * 4], 4); if (L == 1) o[3] = 0; }
    });
    job->px.swap(px);
}

}  // namespace

void rangesStart(RangeMap* job) {
    std::thread([job] {
        auto t0 = std::chrono::steady_clock::now(); SetThreadPriority(GetCurrentThread(), -1); survey(job);
        job->seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); job->done = true;
    }).detach();
}
