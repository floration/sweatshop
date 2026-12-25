// ubxsky.cpp - drives UniverseBox. See ubxsky.h.
// It gives radiance in cd/m^2: a day sky is about 5000, the Milky Way .0005. No single exposure shows both, so the air and the planet are
// exposed the way an eye would settle, and the stars get an exposure of their own.
#include "ubxsky.h"
#include "ubx/host/config.h"
#include "ubx/core/sky.h"
#ifdef _MSC_VER
#pragma optimize("st", off) // it reads settings: small rather than fast
#pragma optimize("gs", on)
#endif
#include "../universebox_src/src/config.cpp"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
#include <math.h>
#include <string.h>
#include <thread>
#include <utility>

extern "C" __declspec(dllimport) void* __stdcall GetCurrentThread(void);
extern "C" __declspec(dllimport) int __stdcall SetThreadPriority(void*, int);

using namespace ubx;

namespace {
float sstep(float a, float b, float x) {
    float t = (x - a) / (b - a);
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return t * t * (3 - 2 * t);
}
float lum(vec3 c) { return .2126f * c.x + .7152f * c.y + .0722f * c.z; }
template <class F> bool overRows(int rows, int threads, const std::atomic<bool>& stop, F fn) {
    std::atomic<int> next{ 0 };
    std::vector<std::thread> pool;
    for (int i = 0; i < threads; i++)
        pool.emplace_back([&] {
            SetThreadPriority(GetCurrentThread(), -1);
            for (int r = next++; r < rows && !stop; r = next++) fn(r);
        });
    for (auto& t : pool) t.join();
    return !stop;
}

// ---- the planet's face: seas, land and clouds, as spak has them
float cell(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xffffff) / 16777215.0f;
}
float vnoise(float x, float y, float z) {
    const int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
    float fx = x - ix, fy = y - iy, fz = z - iz;
    fx = fx * fx * (3 - 2 * fx), fy = fy * fy * (3 - 2 * fy), fz = fz * fz * (3 - 2 * fz);
    auto row = [&](int j, int k) {
        const float a = cell(ix, iy + j, iz + k);
        return a + (cell(ix + 1, iy + j, iz + k) - a) * fx;
    };
    const float a = row(0, 0), b = row(0, 1), l0 = a + (row(1, 0) - a) * fy, l1 = b + (row(1, 1) - b) * fy;
    return l0 + (l1 - l0) * fz;
}
float fbm(float x, float y, float z, int oct) {
    float s = 0, a = .5f, n = 0;
    for (int i = 0; i < oct; i++) {
        s += vnoise(x, y, z) * a;
        n += a;
        a *= .5f;
        x = x * 2.03f + 17.1f, y = y * 2.03f - 3.7f, z = z * 2.03f + 9.2f;
    }
    return s / n;
}
vec3 surface(vec3 n, float& land) {
    const float S = 2.1f;
    const float wx = fbm(n.x * 1.3f + 5, n.y * 1.3f, n.z * 1.3f, 3) - .5f, wz = fbm(n.x * 1.3f, n.y * 1.3f + 7, n.z * 1.3f, 3) - .5f;
    const float c = fbm(n.x * S + wx * .8f, n.y * S + 2, n.z * S + wz * .8f, 7);
    land = sstep(.515f, .53f, c);
    const float shelf = sstep(.47f, .515f, c) * (1 - land), dry = fbm(n.x * 4 + 30, n.y * 4, n.z * 4, 4), rough = fbm(n.x * 14, n.y * 14 + 11, n.z * 14, 5);
    vec3 lc = mix(vec3(.055f, .10f, .035f), vec3(.34f, .25f, .15f), sstep(.48f, .62f, dry));
    lc = mix(lc, vec3(.16f, .13f, .10f), sstep(.55f, .7f, rough) * .6f);
    vec3 col = mix(mix(vec3(.012f, .03f, .075f), vec3(.03f, .085f, .12f), shelf), lc, land);
    const float cw = fbm(n.x * 3 + 40, n.y * 3, n.z * 3, 3), cl = fbm(n.x * 5.5f + cw * 2.2f, n.y * 9 + cw, n.z * 5.5f - cw * 2.2f, 8), cloud = sstep(.5f, .68f, cl) * .92f;
    land *= 1 - cloud * .85f;
    return mix(col, vec3(.78f, .79f, .82f), cloud);
}
float cities(vec3 n) {
    const float a = fbm(n.x * 30, n.y * 30, n.z * 30, 3), b = vnoise(n.x * 260, n.y * 260, n.z * 260), c = vnoise(n.x * 900, n.y * 900, n.z * 900);
    return sstep(.56f, .72f, a) * sstep(.55f, .9f, b) * (.3f + c * c * 1.4f);
}

Config configOf(const float* u) {
    Config c;
    c.seed = (uint32_t)(u[UX_SEED] + .5f);
    c.altitude_m = pow(10.0, (double)u[UX_ALT]);
    c.planet_radius_km = 6360.0 * u[UX_PLANET];
    c.ground_albedo = 1; // the planet's face is laid on afterwards
    c.sun_elevation_deg = u[UX_EL];
    c.sun_azimuth_deg = u[UX_AZ];
    c.sun_temperature_k = u[UX_TEMP];
    c.sun_angular_radius_deg = .2666 * u[UX_SIZE];
    if (u[UX_AIR] < .005f) c.atmosphere_height_km = 0;
    static const double AIR[4][3] = { { 5.802e-6, 13.558e-6, 33.1e-6 }, { 7.5e-6, 30e-6, 11e-6 }, { 31e-6, 13e-6, 6.5e-6 }, { 5.802e-6, 13.558e-6, 33.1e-6 } }; // blue, green, red and round again
    const int a = u[UX_HUE] >= 2 ? 2 : u[UX_HUE] >= 1 ? 1 : 0;
    for (int k = 0; k < 3; k++) c.rayleigh_scatter[k] = (AIR[a][k] + (AIR[a + 1][k] - AIR[a][k]) * (u[UX_HUE] - a)) * u[UX_AIR], c.ozone_absorb[k] *= u[UX_AIR];
    c.mie_scatter *= u[UX_DUST];
    c.mie_absorb *= u[UX_DUST];
    c.airglow_nits *= u[UX_GLOW];
    c.gal_center_altitude_deg = u[UX_GEL];
    c.gal_center_azimuth_deg = u[UX_GAZ];
    c.gal_plane_tilt_deg = u[UX_TILT];
    c.gal_observer_radius_pc = u[UX_OUT] * 1000;
    c.gal_observer_height_pc = u[UX_OVER] * 1000;
    c.arm_count = floorf(u[UX_ARMS] + .5f);
    c.dust_extinction_per_pc *= u[UX_LANES];
    // the disk's density is given where you are; keep the galaxy the same one wherever that is
    const double k = exp(-(c.gal_observer_radius_pc - 8200) / c.disk_scale_length_pc);
    c.disk_local_density *= k;
    c.dust_extinction_per_pc *= exp(-(c.gal_observer_radius_pc - 8200) / c.dust_scale_length_pc);
    // Real arms hardly show from outside; long exposures bring out their young blue stars and dust, so do the same the further up you go
    const double out = sstep(1, 6, u[UX_OVER]);
    c.arm_contrast += 7 * out;
    c.young_fraction += .3 * out;
    c.arm_pitch_deg += 4 * out;
    c.dust_feature_pc += 650 * out;
    c.disk_scale_length_pc += 900 * out;
    c.disk_truncation_pc -= 1500 * out;
    c.star_limiting_mag = u[UX_MAG];
    c.star_psf_px = .62;
    return c;
}
// UniverseBox points at the middle's place in the plane, wherever above the plane you are. Tip the plane so that the knobs are about the middle itself
void aim(UbxParams& P) {
    const float a = atan2f(P.galObserver.z, sqrtf(P.galObserver.x * P.galObserver.x + P.galObserver.y * P.galObserver.y)), c = cosf(a), s = sinf(a);
    const vec4 x = P.galBasisX, z = P.galBasisZ;
    P.galBasisX = vec4(x.x * c - z.x * s, x.y * c - z.y * s, x.z * c - z.z * s, 0.0f);
    P.galBasisZ = vec4(z.x * c + x.x * s, z.y * c + x.y * s, z.z * c + x.z * s, 0.0f);
}
// From outside, UniverseBox's steps are far longer than the disk is thick: go through the disk only, in even ones. Its middle is where it should be only when it is looked at
vec3 disk(const UbxParams& P, const UbxGalColors& C, vec3 d) {
    const vec3 o(P.galObserver.x, P.galObserver.y, P.galObserver.z);
    const float T = 1800, dz = fabsf(d.z) < 1e-5f ? 1e-5f : d.z;
    float a = (-T - o.z) / dz, b = (T - o.z) / dz;
    if (a > b) std::swap(a, b);
    const vec2 r = ubx_ray_sphere(o, d, 18000);
    a = fmaxf(a, fmaxf(r.x, 0)), b = fminf(b, r.y);
    if (b <= a) return vec3(0.0f);
    const int n = 140;
    const float dt = (b - a) / n;
    vec3 L(0.0f), t(1.0f);
    for (int i = 0; i < n; i++) {
        const UbxGalSample s = ubx_galaxy_sample(P, C, o + d * (a + (i + .5f) * dt));
        L += ubx_segment_inscatter(t, s.emission, s.extinction, dt);
        t *= exp(s.extinction * -dt);
    }
    return L * (float)(UBX_LSUN_PC2_TO_NITS * P.galDust2.z);
}
struct Air {
    vec3 L, T, ground;
    bool hit = false;
};
} // namespace

float ubxNight(const float* u) { return u[UX_ALT] > 8 ? .6f : sstep(1, -6, u[UX_EL]) * .95f; }

bool ubxBake(const float* u, int w, int h, int threads, const std::atomic<bool>& stop, std::vector<float>& rgb, UbxLight& light) {
    const float PI_ = 3.14159265f;
    UbxParams P = pack_params(configOf(u), 2 * PI_ / w);
    aim(P);
    const vec3 ro(0.0f, P.observer.y + P.observer.x, 0.0f), sun(P.sunDir.x, P.sunDir.y, P.sunDir.z);
    const bool planet = u[UX_ALT] < 8.99f, airy = P.observer.z > P.observer.y + 1;
    const float alt = P.observer.x;
    auto look = [&](vec3 d) {
        Air a;
        a.T = vec3(1.0f);
        if (!planet) return a;
        const UbxAtmoResult r = ubx_atmosphere(P, ro, d);
        if (airy) a.L = r.radiance, a.T = r.transmittance;
        const vec2 g = ubx_ray_sphere(ro, d, P.observer.y);
        a.hit = g.x > 0;
        if (a.hit) a.ground = ubx_ground_radiance(P, ro + d * g.x);
        return a;
    };
    // ---- worked out at every fourth point; in between only where something changes fast
    const int S = 4, gw = w / S, gh = h / S + 1;
    std::vector<Air> air((size_t)gw * gh);
    std::vector<vec3> gal((size_t)gw * gh);
    const UbxGalColors C = ubx_gal_colors(P);
    const bool outside = u[UX_OVER] > 1.2f;
    if (!overRows(gh, threads, stop, [&](int j) {
            for (int i = 0; i < gw; i++) {
                const vec3 d = ubx_equirect_dir((float)i / gw, (float)j * S / h);
                const size_t k = (size_t)j * gw + i;
                air[k] = look(d);
                if (u[UX_BAND] <= 0) continue;
                if (air[k].hit && j) { // still needed right along the edge
                    const Air up = look(ubx_equirect_dir((float)i / gw, (float)(j - 1) * S / h));
                    if (up.hit) continue;
                }
                const vec3 g = ubx_to_galactic(P, d);
                gal[k] = outside ? disk(P, C, g) : ubx_galaxy_radiance(P, g);
            }
        }))
        return false;

    // ---- how bright it is altogether, and what an eye makes of that
    const double below = airy ? .3 + 4 * sstep(20000, 100000, alt) : 4; // with a black sky it is the lit ground that eyes settle on
    double sum = 0, wt = 0;
    for (int j = 0; j < gh; j++)
        for (int i = 0; i < gw; i++) {
            const Air& a = air[(size_t)j * gw + i];
            const double k = sin(PI_ * j / (gh - 1.0)) * (a.hit ? below : 1);
            sum += k * sqrt((double)lum(a.L + a.T * a.ground * .3f));
            wt += k;
        }
    const float mean = (float)((sum / wt) * (sum / wt)), dark = log10f(mean + 1e-9f);
    const float level = .36f * powf(10, fminf(0, dark - 3.4f) * .25f), K = level / fmaxf(mean, 1e-9f);
    const float show = fmaxf(sstep(-.6f, -2.6f, dark), u[UX_SHOW]);

    // ---- the sun
    vec3 warm(P.sunIlluminance.x, P.sunIlluminance.y, P.sunIlluminance.z), through(1.0f);
    warm = warm / fmaxf(warm.x, fmaxf(warm.y, warm.z));
    if (planet) {
        through = airy ? ubx_transmittance(P, ro, sun) : vec3(1.0f);
        if (ubx_ray_sphere(ro, sun, P.observer.y).x > 0) through = vec3(0.0f);
    }
    vec3 seen = warm * through;
    const float most = fmaxf(seen.x, fmaxf(seen.y, seen.z));
    if (most > 1e-6f) seen = seen / most;
    light.strength = most < 1e-6f ? 0 : powf(most, .45f);
    light.sun[0] = seen.x, light.sun[1] = seen.y, light.sun[2] = seen.z;
    const float px = 2 * PI_ / w, sr = fmaxf(P.sunDir.w, px * .75f), glare = 45 * fminf(1, most * 8);

    // ---- from close to the ground its far end fades into the air
    const bool low = planet && airy && alt < 30000;
    const float dip = planet ? acosf(fminf(1, P.observer.y / ro.y)) : 0;
    std::vector<vec3> rim(low ? gw : 0);
    if (low && !overRows(gw, threads, stop, [&](int i) {
            const float a = ((float)i / gw - .5f) * 2 * PI_, e = -dip + .012f;
            rim[i] = look(vec3(sinf(a) * cosf(e), sinf(e), -cosf(a) * cosf(e))).L;
        }))
        return false;
    const float lands = u[UX_LANDS] * sstep(8000, 60000, alt), starry = 26 * (4096.0f / w) * (4096.0f / w);
    const vec3 plain = vec3(1.0f, .95f, .84f) * u[UX_GROUND];

    rgb.resize((size_t)w * h * 3);
    return overRows(h, threads, stop, [&](int y) {
        const float v = (y + .5f) / h, gy = v * h / S;
        const int j0 = (int)gy;
        const float fy = gy - j0;
        for (int x = 0; x < w; x++) {
            const vec3 d = ubx_equirect_dir((x + .5f) / w, v);
            const float gx = (x + .5f) / S;
            const int i0 = (int)gx % gw, i1 = (i0 + 1) % gw;
            const float fx = gx - (int)gx, k[4] = { (1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy };
            const size_t at[4] = { (size_t)j0 * gw + i0, (size_t)j0 * gw + i1, (size_t)(j0 + 1) * gw + i0, (size_t)(j0 + 1) * gw + i1 };
            Air a;
            if (planet) {
                float lo = 1e30f, hi = 0;
                bool same = true;
                for (size_t q : at) {
                    const float l = lum(air[q].L + air[q].T * air[q].ground * .3f) + lum(air[q].T) * .02f * mean;
                    lo = fminf(lo, l), hi = fmaxf(hi, l);
                    same = same && air[q].hit == air[at[0]].hit;
                }
                if (!same || hi > lo * 1.35f + mean * .01f) a = look(d);
                else {
                    a.hit = air[at[0]].hit;
                    for (int q = 0; q < 4; q++) a.L += air[at[q]].L * k[q], a.T += air[at[q]].T * k[q], a.ground += air[at[q]].ground * k[q];
                }
            } else
                a.T = vec3(1.0f);
            vec3 near_ = a.L, add(0.0f);
            if (a.hit) {
                vec3 face = plain;
                const vec3 n = normalize(ro + d * ubx_ray_sphere(ro, d, P.observer.y).x);
                float land = 0;
                if (lands > 0) {
                    face = mix(face, surface(n, land) * (.4f + 2 * u[UX_GROUND]), lands);
                    const float off = sstep(.02f, -.12f, dot(n, sun));
                    if (off > 0 && land > 0) add = a.T * vec3(1.0f, .6f, .26f) * (cities(n) * land * off * lands * .8f);
                }
                near_ += a.T * a.ground * face;
                if (low) {
                    const float down = -asinf(d.y) - dip;
                    near_ = mix(rim[i0] * (1 - fx) + rim[i1] * fx, near_, sstep(0, .38f, down) * .85f);
                }
            }
            vec3 c = near_ * K;
            const float l = lum(c);
            if (l > 1e-7f) {
                c = max(mix(vec3(l), c, 1.05f), 0.0f) * ((1 - expf(-1.2f * l)) / l);
                const float m = fmaxf(c.x, fmaxf(c.y, c.z)), over = sstep(.35f, 1.5f, m); // bright light bleaches: no pure yellow
                c = mix(c, vec3(m), .1f + .13f * over) * (m > 1 ? (1 + .35f * (m - 1)) / m : 1);
            }
            c += add;
            if (!a.hit) {
                if (show > 0) {
                    vec3 g = (gal[at[0]] * k[0] + gal[at[1]] * k[1] + gal[at[2]] * k[2] + gal[at[3]] * k[3]) * (110.0f * u[UX_BAND]);
                    g = g * fminf(3, lum(g) / .042f); // darker in between, so the band stands out the way it does to eyes that got used to the dark
                    const vec3 st = ubx_stars_radiance(P, ubx_to_galactic(P, d)) * starry;
                    vec3 f = vec3(g.x * .9f, g.y * .95f, g.z * 1.25f) + st;
                    const float m = fmaxf(f.x, fmaxf(f.y, f.z));
                    if (m > 1e-7f) f = f * ((1 - expf(-m)) * 1.1f / m);
                    c += a.T * f * show;
                }
                const float off = length(d - sun);
                if (most > 1e-6f && off < sr + px) c += seen * (glare * sstep(sr + px * .5f, sr - px * .5f, off) * (.6f + .4f * sqrtf(fmaxf(0, 1 - off * off / (sr * sr)))));
            }
            float* o = &rgb[((size_t)y * w + x) * 3];
            o[0] = c.x, o[1] = c.y, o[2] = c.z;
            for (int q = 0; q < 3; q++)
                if (!(o[q] >= 0)) o[q] = 0;
        }
    });
}
