// skybake.cpp - drives the UniverseBox core (universebox_src/include/ubx/core, the CPU side of its C++/GLSL shared code)
// to bake SPAK's backdrop. Kept in its own translation unit so the ubx GLSL-style names never meet windows.h.
//
// Layers: UniverseBox gives physically based radiance in cd/m^2. The sunlit planet is ~10^4 cd/m^2 and the Milky Way
// ~10^-4, so no single exposure shows both (that is why photos from orbit have black skies). Like a composited
// matte painting we expose the near layer (atmosphere + ground) and the far layer (galaxy + stars, seen through the
// atmosphere's transmittance) separately. The ground gets our own albedo map (oceans, continents, clouds) because the
// milestone-1 core models the planet as flat grey, plus city lights on the night side.
#include "skybake.h"
#include "ubx/host/config.h"
#include "ubx/core/sky.h"
#include "../universebox_src/src/config.cpp"

#include <chrono>
#include <thread>
#include <stdio.h>
#include <string.h>
#include <math.h>

using namespace ubx;

float halfToFloat(uint16_t h) {
    uint32_t s = (h >> 15) & 1, e = (h >> 10) & 31, m = h & 1023, f;
    if (e == 0) { if (m == 0) f = s << 31; else { e = 1; while (!(m & 1024)) { m <<= 1; e--; } m &= 1023; f = (s << 31) | ((e + 112) << 23) | (m << 13); } }
    else if (e == 31) f = (s << 31) | 0x7f800000u | (m << 13);
    else f = (s << 31) | ((e + 112) << 23) | (m << 13);
    float r; memcpy(&r, &f, 4); return r;
}
uint16_t floatToHalf(float x) {
    if (!(x == x)) x = 0; if (x > 65000.0f) x = 65000.0f; if (x < -65000.0f) x = -65000.0f;
    uint32_t f; memcpy(&f, &x, 4); uint32_t s = (f >> 16) & 0x8000; int e = (int)((f >> 23) & 255) - 127 + 15; uint32_t m = f & 0x7fffff;
    if (e <= 0) { if (e < -10) return (uint16_t)s; m |= 0x800000; uint32_t sh = (uint32_t)(14 - e); uint32_t hm = m >> sh; if ((m >> (sh - 1)) & 1) hm++; return (uint16_t)(s | hm); }
    uint32_t hm = m >> 13; if (m & 0x1000) { hm++; if (hm == 1024) { hm = 0; e++; } } if (e >= 31) return (uint16_t)(s | 0x7bff);
    return (uint16_t)(s | (e << 10) | hm);
}

namespace {

// ---- our planet surface: value-noise fbm on the unit sphere ----
inline float hash3(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xffffff) / 16777215.0f;
}
inline float vnoise(float x, float y, float z) {
    int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z); float fx = x - ix, fy = y - iy, fz = z - iz;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
    float a = hash3(ix, iy, iz), b = hash3(ix + 1, iy, iz), c = hash3(ix, iy + 1, iz), d = hash3(ix + 1, iy + 1, iz);
    float e = hash3(ix, iy, iz + 1), f = hash3(ix + 1, iy, iz + 1), g = hash3(ix, iy + 1, iz + 1), h = hash3(ix + 1, iy + 1, iz + 1);
    float l0 = (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
    float l1 = (e + (f - e) * fx) + ((g + (h - g) * fx) - (e + (f - e) * fx)) * fy;
    return l0 + (l1 - l0) * fz;
}
inline float fbm(float x, float y, float z, int oct) {
    float s = 0, a = 0.5f, n = 0;
    for (int i = 0; i < oct; i++) { s += vnoise(x, y, z) * a; n += a; a *= 0.5f; x = x * 2.03f + 17.1f; y = y * 2.03f - 3.7f; z = z * 2.03f + 9.2f; }
    return s / n;
}
inline float sstep(float a, float b, float x) { float t = (x - a) / (b - a); t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }

struct Surface { vec3 albedo; float land; };
Surface surface(vec3 n) {
    const float S = 2.1f;
    float wx = fbm(n.x * 1.3f + 5.0f, n.y * 1.3f, n.z * 1.3f, 3) - 0.5f, wz = fbm(n.x * 1.3f, n.y * 1.3f + 7.0f, n.z * 1.3f, 3) - 0.5f;
    float c = fbm(n.x * S + wx * 0.8f, n.y * S + 2.0f, n.z * S + wz * 0.8f, 6);
    float land = sstep(0.515f, 0.53f, c);
    float shelf = sstep(0.47f, 0.515f, c) * (1 - land);
    float dry = fbm(n.x * 4.0f + 30.0f, n.y * 4.0f, n.z * 4.0f, 4);
    float rough = fbm(n.x * 14.0f, n.y * 14.0f + 11.0f, n.z * 14.0f, 4);
    vec3 green(0.055f, 0.10f, 0.035f), desert(0.34f, 0.25f, 0.15f), rock(0.16f, 0.13f, 0.10f);
    vec3 lc = mix(green, desert, sstep(0.48f, 0.62f, dry));
    lc = mix(lc, rock, sstep(0.55f, 0.7f, rough) * 0.6f);
    vec3 ocean(0.012f, 0.03f, 0.075f), shallow(0.03f, 0.085f, 0.12f);
    vec3 oc = mix(ocean, shallow, shelf);
    vec3 col = mix(oc, lc, land);
    // clouds: swirled bands
    float cw = fbm(n.x * 3.0f + 40.0f, n.y * 3.0f, n.z * 3.0f, 3);
    float cl = fbm(n.x * 5.5f + cw * 2.2f, n.y * 9.0f + cw, n.z * 5.5f - cw * 2.2f, 6);
    float cloud = sstep(0.5f, 0.68f, cl) * 0.92f;
    col = mix(col, vec3(0.78f, 0.79f, 0.82f), cloud);
    Surface s; s.albedo = col; s.land = land * (1 - cloud * 0.85f); return s;
}
inline float cityLights(vec3 n) {
    float a = fbm(n.x * 30.0f, n.y * 30.0f, n.z * 30.0f, 3), b = vnoise(n.x * 260.0f, n.y * 260.0f, n.z * 260.0f), c = vnoise(n.x * 900.0f, n.y * 900.0f, n.z * 900.0f);
    return sstep(0.56f, 0.72f, a) * sstep(0.55f, 0.9f, b) * (0.3f + c * c * 1.4f);
}

vec3 cubeDir(int face, float s, float t) {   // same convention as universebox_src/src/bake.cpp (Vulkan cube faces)
    vec3 d;
    switch (face) {
        case 0: d = vec3(1.0f, -t, -s); break;
        case 1: d = vec3(-1.0f, -t, s); break;
        case 2: d = vec3(s, 1.0f, t); break;
        case 3: d = vec3(s, -1.0f, -t); break;
        case 4: d = vec3(s, -t, 1.0f); break;
        default: d = vec3(-s, -t, -1.0f); break;
    }
    return normalize(d);
}

const uint32_t CACHE_MAGIC = 0x4b415053u, CACHE_VER = 8;

}  // namespace

void skyBakeRun(SkyBake* job, int size, const char* cachePath) {
    job->size = size; job->rowsTotal = 6 * size; job->rowsDone = 0;
    size_t n = (size_t)6 * size * size * 4;
    if (cachePath) {
        FILE* f = fopen(cachePath, "rb");
        if (f) {
            uint32_t hd[3] = {};
            bool ok = fread(hd, 4, 3, f) == 3 && hd[0] == CACHE_MAGIC && hd[1] == CACHE_VER && (int)hd[2] == size;
            if (ok) { job->day.resize(n); job->night.resize(n); ok = fread(job->day.data(), 2, n, f) == n && fread(job->night.data(), 2, n, f) == n; }
            fclose(f);
            if (ok) { job->fromCache = true; job->rowsDone = job->rowsTotal; job->done = true; return; }
        }
    }
    auto t0 = std::chrono::steady_clock::now();
    std::vector<uint16_t> day(n), night(n);

    Config cd; cd.seed = 11; cd.altitude_m = SKY_ALT_KM * 1000.0; cd.planet_radius_km = SKY_PLANET_R_KM; cd.ground_albedo = 1.0;
    cd.sun_elevation_deg = SKY_SUN_EL_DEG; cd.sun_azimuth_deg = SKY_SUN_AZ_DEG; cd.star_limiting_mag = 10.0; cd.galaxy_steps = 72;
    cd.gal_center_altitude_deg = 18.0; cd.gal_center_azimuth_deg = 160.0; cd.gal_plane_tilt_deg = 70.0;
    Config cn = cd; cn.sun_elevation_deg = -SKY_SUN_EL_DEG; cn.sun_azimuth_deg = SKY_SUN_AZ_DEG + 180.0;
    const double pixelAngle = 2.0 / size;
    const UbxParams PD = pack_params(cd, pixelAngle), PN = pack_params(cn, pixelAngle);
    const vec3 sunD(PD.sunDir.x, PD.sunDir.y, PD.sunDir.z), sunN(PN.sunDir.x, PN.sunDir.y, PN.sunDir.z);
    const float kNearDay = 1.0f / 21000.0f, kNearNight = 1.0f / 2500.0f, kFar = 260.0f;
    const vec3 cityCol(1.0f, 0.6f, 0.26f);

    int threads = (int)std::thread::hardware_concurrency(); if (threads < 1) threads = 4; if (threads > 1) threads -= 0;
    std::atomic<int> next{0};
    auto work = [&]() {
        for (int row = next++; row < 6 * size; row = next++) {
            int face = row / size, y = row % size;
            for (int x = 0; x < size; x++) {
                float s = 2.0f * (x + 0.5f) / size - 1.0f, t = 2.0f * (y + 0.5f) / size - 1.0f;
                vec3 d = cubeDir(face, s, t);
                vec3 ro(0.0f, PD.observer.y + PD.observer.x, 0.0f);
                UbxAtmoResult aD = ubx_atmosphere(PD, ro, d), aN = ubx_atmosphere(PN, ro, d);
                vec3 outD, outN;
                if (aD.hitGround > 0.5f) {
                    vec3 gp = aD.groundPos, nrm = normalize(gp);
                    Surface sf = surface(nrm);
                    vec3 gD = ubx_ground_radiance(PD, gp) * sf.albedo, gN = ubx_ground_radiance(PN, gp) * sf.albedo;
                    float cl = cityLights(nrm) * sf.land;
                    float nightD = sstep(0.02f, -0.12f, dot(nrm, sunD)), nightN = sstep(0.02f, -0.12f, dot(nrm, sunN));
                    outD = (aD.radiance + aD.transmittance * gD) * kNearDay + aD.transmittance * cityCol * (cl * nightD * 0.4f);
                    outN = (aN.radiance + aN.transmittance * gN) * kNearNight + aN.transmittance * cityCol * (cl * nightN * 0.4f);
                } else {
                    vec3 dg = ubx_to_galactic(PD, d);
                    vec3 far = ubx_galaxy_radiance(PD, dg) * kFar + ubx_stars_radiance(PD, dg) * (kFar * 0.6f);
                    float pk = fmaxf(far.x, fmaxf(far.y, far.z)); if (pk > 2.5f) far = far * (2.5f / pk);   // keep single bright stars from blooming into discs
                    outD = aD.radiance * kNearDay + aD.transmittance * far;
                    outN = aN.radiance * kNearNight + aN.transmittance * far;
                }
                size_t o = (((size_t)face * size + y) * size + x) * 4;
                day[o] = floatToHalf(outD.x); day[o + 1] = floatToHalf(outD.y); day[o + 2] = floatToHalf(outD.z); day[o + 3] = floatToHalf(1.0f);
                night[o] = floatToHalf(outN.x); night[o + 1] = floatToHalf(outN.y); night[o + 2] = floatToHalf(outN.z); night[o + 3] = floatToHalf(1.0f);
            }
            job->rowsDone++;
        }
    };
    std::vector<std::thread> pool;
    for (int i = 0; i < threads; i++) pool.emplace_back(work);
    for (auto& th : pool) th.join();
    job->day.swap(day); job->night.swap(night);
    job->seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count();
    if (cachePath) {
        FILE* f = fopen(cachePath, "wb");
        if (f) { uint32_t hd[3] = { CACHE_MAGIC, CACHE_VER, (uint32_t)size }; fwrite(hd, 4, 3, f); fwrite(job->day.data(), 2, n, f); fwrite(job->night.data(), 2, n, f); fclose(f); }
    }
    job->done = true;
}

void skyBakeStart(SkyBake* job, int size, const char* cachePath) {
    std::string path = cachePath ? cachePath : "";
    std::thread([job, size, path]() {
        // leave the main thread breathing room while the game runs
        skyBakeRun(job, size, path.empty() ? nullptr : path.c_str());
    }).detach();
}
