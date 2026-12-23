// skybake.cpp - drives UniverseBox to make the game's skies. See skybake.h.
// UniverseBox gives physical radiance in cd/m^2: a day sky is ~5000, dusk ~10, the Milky Way ~0.0005. No single exposure
// shows them all, so each time of day is scaled to the brightness an eye would settle on, and the stars get their own.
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

const float PI_ = 3.14159265f;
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
Config verano(int s) {
    Config c; c.seed = 23; c.altitude_m = 300; c.view_steps = 40; c.light_steps = 10; c.sun_azimuth_deg = 0; if (s >= 0) c.sun_elevation_deg = SKY_EL[s];
    static const double HAZE[LUT_N] = { 2.6e-6, 2.8e-6, 9.0e-6, 5.0e-6, 3.0e-6 }; if (s >= 0) { c.mie_scatter = HAZE[s]; c.mie_absorb = HAZE[s] * 0.11; }     // clean air in the morning, a day's dust in it by sunset
    c.star_limiting_mag = 6.8; c.star_psf_px = 0.42; c.galaxy_steps = 64; c.dust_extinction_per_pc = 0.0015; c.dust_clumpiness = 0.85; c.gal_center_altitude_deg = 10; c.gal_center_azimuth_deg = 24; c.gal_plane_tilt_deg = 24;     // the roads head north (-Z), so the Milky Way stands over them
    return c;
}
float lum(const float* c) { return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2]; }

}  // namespace

void skyLutBake(SkyLut& out) {
    auto t0 = std::chrono::steady_clock::now(); const float deg = PI_ / 180;
    static const float LEVEL[LUT_N] = { 0.27f, 0.33f, 0.24f, 0.070f, 0.022f };     // how bright each sky is on average (linear, as the game's lights count it)
    std::vector<float> raw((size_t)LUT_AZ * LUT_EL * LUT_N * 3); UbxParams P[LUT_N]; for (int s = 0; s < LUT_N; s++) P[s] = pack_params(verano(s), 0.003);
    overRows(LUT_N * LUT_EL, [&](int row) {
        int s = row / LUT_EL, j = row % LUT_EL; float v = j / (LUT_EL - 1.0f), el = v * v * PI_ * 0.5f; if (el < 0.002f) el = 0.002f;     // rows and columns crowd towards the horizon and the sun
        vec3 ro(0.0f, P[s].observer.y + P[s].observer.x, 0.0f);
        for (int i = 0; i < LUT_AZ; i++) {
            float u = i / (LUT_AZ - 1.0f), az = u * u * PI_; vec3 d(cosf(el) * sinf(az), sinf(el), -cosf(el) * cosf(az));
            vec3 L = ubx_atmosphere(P[s], ro, d).radiance; float* o = &raw[((size_t)row * LUT_AZ + i) * 3]; o[0] = L.x; o[1] = L.y; o[2] = L.z;
        }
    });
    out.px.assign((size_t)LUT_AZ * LUT_EL * LUT_N * 4, 0);
    for (int s = 0; s < LUT_N; s++) {
        float* r = &raw[(size_t)s * LUT_EL * LUT_AZ * 3]; double sum = 0, wt = 0;
        for (int j = 0; j < LUT_EL; j++) for (int i = 0; i < LUT_AZ; i++) {   // the average over the dome, by solid angle, not letting the glare round the sun run away with it
            float v = j / (LUT_EL - 1.0f), u = i / (LUT_AZ - 1.0f); double w = cosf(v * v * PI_ * 0.5f) * (v + 0.01) * (u + 0.01); sum += w * sqrtf(lum(r + (j * LUT_AZ + i) * 3) + 1e-9f); wt += w;
        }
        float ex = LEVEL[s] / (float)((sum / wt) * (sum / wt)); double hor[3] = {}, top[3] = {}, west[3] = {}, hw = 0, tw = 0, ww = 0;
        for (int j = 0; j < LUT_EL; j++) for (int i = 0; i < LUT_AZ; i++) {
            float* q = r + (j * LUT_AZ + i) * 3; for (int k = 0; k < 3; k++) q[k] *= ex;
            float l = lum(q), k = l > 0.9f ? (0.9f + 1.5f * (1 - expf(-(l - 0.9f) / 1.5f))) / l : 1;     // the glare round the sun rolls off instead of burning a hole
            uint16_t* o = &out.px[((size_t)(s * LUT_EL + j) * LUT_AZ + i) * 4]; for (int c = 0; c < 3; c++) { q[c] *= k; o[c] = toHalf(q[c]); } o[3] = toHalf(1);
            float v = j / (LUT_EL - 1.0f), u = i / (LUT_AZ - 1.0f), el = v * v * 90, az = u * u * 180; double w = (v + 0.01) * (u + 0.01) * cosf(el * deg);
            if (el > 1 && el < 14) { hw += w; for (int c = 0; c < 3; c++) hor[c] += w * q[c]; if (az < 40) { ww += w; for (int c = 0; c < 3; c++) west[c] += w * q[c]; } }
            if (el > 45) { tw += w; for (int c = 0; c < 3; c++) top[c] += w * q[c]; }
        }
        for (int c = 0; c < 3; c++) { out.hor[s][c] = (float)(hor[c] / hw); out.top[s][c] = (float)(top[c] / tw); out.west[s][c] = (float)(west[c] / ww); }
        float el = SKY_EL[s] * deg; vec3 T = ubx_transmittance(P[s], vec3(0.0f, P[s].observer.y + P[s].observer.x, 0.0f), vec3(0.0f, sinf(el), -cosf(el))); out.sunT[s][0] = T.x; out.sunT[s][1] = T.y; out.sunT[s][2] = T.z;
    }
    out.seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); out.ready = true;
}

void starMapStart(StarMap* job) {
    std::thread([job] {
        auto t0 = std::chrono::steady_clock::now(); SetThreadPriority(GetCurrentThread(), -1); const UbxParams P = pack_params(verano(-1), 6.2831853 / STAR_W);
        // the band of the galaxy is soft: an eighth of the resolution is plenty, and it's the slow part
        const int GD = 8, GW = STAR_W / GD, GH = STAR_H / GD; std::vector<vec3> gal((size_t)GW * GH);
        overRows(GH, [&](int y) { for (int x = 0; x < GW; x++) gal[(size_t)y * GW + x] = ubx_galaxy_radiance(P, ubx_to_galactic(P, ubx_equirect_dir((x + 0.5f) / GW, (y + 0.5f) / GH))); });
        job->band = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); std::vector<uint8_t> px((size_t)STAR_W * STAR_H * 4);
        overRows(STAR_H, [&](int y) {
            for (int x = 0; x < STAR_W; x++) {
                float gx = (x + 0.5f) / GD - 0.5f, gy = (y + 0.5f) / GD - 0.5f; int x0 = (int)floorf(gx), y0 = (int)floorf(gy); float fx = gx - x0, fy = gy - y0;
                auto G = [&](int a, int b) { b = b < 0 ? 0 : b >= GH ? GH - 1 : b; return gal[(size_t)b * GW + ((a % GW) + GW) % GW]; };
                vec3 g = (G(x0, y0) * (1 - fx) + G(x0 + 1, y0) * fx) * (1 - fy) + (G(x0, y0 + 1) * (1 - fx) + G(x0 + 1, y0 + 1) * fx) * fy;
                vec3 s = ubx_stars_radiance(P, ubx_to_galactic(P, ubx_equirect_dir((x + 0.5f) / STAR_W, (y + 0.5f) / STAR_H)));
                g = g * 110.0f; float l = 0.2126f * g.x + 0.7152f * g.y + 0.0722f * g.z, k2 = l / 0.030f; if (k2 > 3) k2 = 3;   // darken the space between, so the band stands out the way it does to eyes that have adapted
                float v[3] = { g.x * 0.72f * k2 + s.x * 55, g.y * 0.80f * k2 + s.y * 55, g.z * 1.15f * k2 + s.z * 55 }; uint8_t* o = &px[((size_t)y * STAR_W + x) * 4];
                for (int k = 0; k < 3; k++) o[k] = (uint8_t)(powf(1 - expf(-v[k]), 1 / 2.2f) * 255 + 0.5f);
                o[3] = 255;
            }
        });
        job->px.swap(px); job->seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); job->done = true;
    }).detach();
}
