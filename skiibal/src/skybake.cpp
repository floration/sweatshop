// skybake.cpp - drives UniverseBox to make the game's sky. See skybake.h.
// UniverseBox gives physical radiance in cd/m^2: a day sky is ~5000, twilight ~1, the Milky Way ~0.0005. No single
// exposure shows them all, so each sun height is exposed the way an eye would settle, and the stars get their own.
#include "skybake.h"
#include "ubx/host/config.h"
#include "ubx/core/sky.h"
#include "../universebox_src/src/config.cpp"
#include <chrono>
#include <thread>
#include <string.h>
#include <math.h>

extern "C" __declspec(dllimport) void* __stdcall GetCurrentThread(void);
extern "C" __declspec(dllimport) int __stdcall SetThreadPriority(void*, int);

using namespace ubx;

namespace {

uint16_t toHalf(float x) {   // for values 0..1000, which is all there is here
    if (!(x > 6.2e-5f)) return 0;
    uint32_t f; memcpy(&f, &x, 4); f += 0x1000; return (uint16_t)(((f >> 23) - 112) << 10 | ((f >> 13) & 1023));
}
int threadCount() { int n = (int)std::thread::hardware_concurrency() / 2; return n < 1 ? 1 : n > 10 ? 10 : n; }
template <class F> void overRows(int rows, F fn) {   // run fn(row) for every row, sharing them out
    std::atomic<int> next{ 0 }; std::vector<std::thread> pool;
    for (int i = 0, n = threadCount(); i < n; i++) pool.emplace_back([&] { SetThreadPriority(GetCurrentThread(), -1); for (int r = next++; r < rows; r = next++) fn(r); });
    for (auto& t : pool) t.join();
}
// how bright the whole sky should look (linear, 1 = white) with the sun at this height
float skyLevel(float el) {
    static const float K[][2] = { { -20, 0.0022f }, { -16, 0.0032f }, { -12, 0.0085f }, { -8, 0.024f }, { -5, 0.055f }, { -2, 0.11f }, { 1, 0.17f }, { 6, 0.25f }, { 15, 0.34f }, { 60, 0.40f } };
    for (int i = 1; i < 10; i++) if (el <= K[i][0]) { float t = (el - K[i - 1][0]) / (K[i][0] - K[i - 1][0]); return K[i - 1][1] * powf(K[i][1] / K[i - 1][1], t < 0 ? 0 : t); }
    return 0.40f;
}
Config mountain() {   // up in the snow, far north: the galaxy's band stands up over the valley you ski down (+Z)
    Config c; c.seed = 11; c.altitude_m = 2500; c.view_steps = 24; c.light_steps = 7; c.star_limiting_mag = 6.8; c.star_psf_px = 0.70; c.galaxy_steps = 64;
    c.gal_center_altitude_deg = 12; c.gal_center_azimuth_deg = 205; c.gal_plane_tilt_deg = 28; return c;
}

}  // namespace

void skyLutBake(SkyLut& out) {
    auto t0 = std::chrono::steady_clock::now();
    const float PI_ = 3.14159265f;
    std::vector<float> raw((size_t)LUT_AZ * LUT_EL * LUT_SUN * 3); UbxParams P[LUT_SUN];
    for (int s = 0; s < LUT_SUN; s++) { Config c = mountain(); c.sun_elevation_deg = LUT_SUN0 + LUT_SUNSTEP * s; c.sun_azimuth_deg = 0; P[s] = pack_params(c, 0.003); }
    overRows(LUT_SUN * LUT_EL, [&](int row) {
        int s = row / LUT_EL, j = row % LUT_EL; float v = j / (LUT_EL - 1.0f), el = v * v * PI_ * 0.5f;   // rows and columns crowd towards the horizon and the sun
        vec3 ro(0.0f, P[s].observer.y + P[s].observer.x, 0.0f);
        for (int i = 0; i < LUT_AZ; i++) {
            float u = i / (LUT_AZ - 1.0f), az = u * u * PI_; vec3 d(cosf(el) * sinf(az), sinf(el), -cosf(el) * cosf(az));
            vec3 L = ubx_atmosphere(P[s], ro, d).radiance; float* o = &raw[((size_t)row * LUT_AZ + i) * 3]; o[0] = L.x; o[1] = L.y; o[2] = L.z;
        }
    });
    out.px.assign((size_t)LUT_AZ * LUT_EL * LUT_SUN * 4, 0);
    for (int s = 0; s < LUT_SUN; s++) {
        const float* r = &raw[(size_t)s * LUT_EL * LUT_AZ * 3]; double sum = 0, wt = 0;
        for (int j = 0; j < LUT_EL; j++) for (int i = 0; i < LUT_AZ; i++) {   // the average over the dome, by solid angle, not letting the glare round the sun run away with it
            float v = j / (LUT_EL - 1.0f), u = i / (LUT_AZ - 1.0f); double w = cos(v * v * PI_ * 0.5) * (v + 0.01) * (u + 0.01); const float* q = r + (j * LUT_AZ + i) * 3;
            sum += w * pow(0.2126 * q[0] + 0.7152 * q[1] + 0.0722 * q[2] + 1e-9, 0.5); wt += w;
        }
        float avg = (float)((sum / wt) * (sum / wt)), ex = skyLevel(LUT_SUN0 + LUT_SUNSTEP * s) / avg;
        for (int k = 0; k < LUT_EL * LUT_AZ; k++) {
            uint16_t* o = &out.px[((size_t)s * LUT_EL * LUT_AZ + k) * 4]; float c[3]; for (int q = 0; q < 3; q++) c[q] = r[k * 3 + q] * ex;
            float l = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
            for (int q = 0; q < 3; q++) { float x = l + (c[q] - l) * 1.12f; o[q] = toHalf(powf(1 - expf(-(x > 0 ? x : 0) * 1.15f), 1 / 2.2f)); }
            o[3] = toHalf(1);
        }
        const float deg = PI_ / 180, el = (LUT_SUN0 + LUT_SUNSTEP * s) * deg; vec3 T = ubx_transmittance(P[s], vec3(0.0f, P[s].observer.y + P[s].observer.x, 0.0f), vec3(0.0f, sinf(el), -cosf(el)));
        out.sunT[s][0] = T.x; out.sunT[s][1] = T.y; out.sunT[s][2] = T.z;
    }
    out.seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count();
}

void starMapStart(StarMap* job, const std::atomic<bool>* after) {
    std::thread([job, after] {
        while (after && !*after) std::this_thread::sleep_for(std::chrono::milliseconds(20));
        auto t0 = std::chrono::steady_clock::now(); SetThreadPriority(GetCurrentThread(), -1);
        const UbxParams P = pack_params(mountain(), 6.2831853 / STAR_W);
        // the band of the galaxy is soft: an eighth of the resolution is plenty, and it's the slow part
        const int GD = 8, GW = STAR_W / GD, GH = STAR_H / GD; std::vector<vec3> gal((size_t)GW * GH);
        overRows(GH, [&](int y) { for (int x = 0; x < GW; x++) gal[(size_t)y * GW + x] = ubx_galaxy_radiance(P, ubx_to_galactic(P, ubx_equirect_dir((x + 0.5f) / GW, (y + 0.5f) / GH))); });
        std::vector<uint8_t> px((size_t)STAR_W * STAR_H * 4);
        overRows(STAR_H, [&](int y) {
            for (int x = 0; x < STAR_W; x++) {
                float gx = (x + 0.5f) / GD - 0.5f, gy = (y + 0.5f) / GD - 0.5f; int x0 = (int)floorf(gx), y0 = (int)floorf(gy); float fx = gx - x0, fy = gy - y0;
                auto G = [&](int a, int b) { b = b < 0 ? 0 : b >= GH ? GH - 1 : b; return gal[(size_t)b * GW + ((a % GW) + GW) % GW]; };
                vec3 g = (G(x0, y0) * (1 - fx) + G(x0 + 1, y0) * fx) * (1 - fy) + (G(x0, y0 + 1) * (1 - fx) + G(x0 + 1, y0 + 1) * fx) * fy;
                vec3 s = ubx_stars_radiance(P, ubx_to_galactic(P, ubx_equirect_dir((x + 0.5f) / STAR_W, (y + 0.5f) / STAR_H)));
                g = g * 110.0f; float l = 0.2126f * g.x + 0.7152f * g.y + 0.0722f * g.z, k2 = l / 0.030f; if (k2 > 3) k2 = 3;   // darken the space between, so the band stands out the way it does to eyes that have adapted
                vec3 c = vec3(g.x * 0.88f, g.y * 0.95f, g.z * 1.30f) * k2 + s * 75.0f; float v[3] = { c.x, c.y, c.z }; uint8_t* o = &px[((size_t)y * STAR_W + x) * 4];
                for (int k = 0; k < 3; k++) o[k] = (uint8_t)(powf(1 - expf(-v[k]), 1 / 2.2f) * 255 + 0.5f); o[3] = 255;
            }
        });
        job->px.swap(px); job->seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); job->done = true;
    }).detach();
}
