// Resolved stars on the celestial sphere.
//
// Stars live in cells of a cube map laid out in the *galactic* frame, so the
// sky turns rigidly with the galaxy as the observer's orientation changes.
// For every cell the expected star count follows
//   * the observed cumulative magnitude distribution N(<m) ~ 10^(slope * m)
//   * a galactic-latitude concentration from integrating an exponential disk
//     out to the distance at which the faintest stars are seen
// and the count is Poisson-sampled from the cell's hash. Each star gets a
// magnitude (inverse CDF), a temperature from the spectral-class mix of
// naked-eye stars, and is splatted with an energy-conserving Gaussian PSF.
#ifndef UBX_CORE_STARS_H
#define UBX_CORE_STARS_H
#include "color.h"
#include "hash.h"
#include "params.h"

UBX_NS_BEGIN

// Illuminance (lux) of a zero-magnitude star (V band).
#define UBX_MAG0_LUX 2.54e-6
#define UBX_MAX_STARS_PER_CELL 24

UBX_FN void ubx_cube_face(int f, UBX_OUT(vec3) n, UBX_OUT(vec3) u, UBX_OUT(vec3) v) {
    if (f == 0)      { n = vec3( 1.0, 0.0, 0.0); u = vec3(0.0, 1.0, 0.0); v = vec3(0.0, 0.0, 1.0); }
    else if (f == 1) { n = vec3(-1.0, 0.0, 0.0); u = vec3(0.0, 0.0, 1.0); v = vec3(0.0, 1.0, 0.0); }
    else if (f == 2) { n = vec3(0.0,  1.0, 0.0); u = vec3(0.0, 0.0, 1.0); v = vec3(1.0, 0.0, 0.0); }
    else if (f == 3) { n = vec3(0.0, -1.0, 0.0); u = vec3(1.0, 0.0, 0.0); v = vec3(0.0, 0.0, 1.0); }
    else if (f == 4) { n = vec3(0.0, 0.0,  1.0); u = vec3(1.0, 0.0, 0.0); v = vec3(0.0, 1.0, 0.0); }
    else             { n = vec3(0.0, 0.0, -1.0); u = vec3(0.0, 1.0, 0.0); v = vec3(1.0, 0.0, 0.0); }
}

// Relative star density toward galactic direction dg (sky average = 1).
UBX_FN float ubx_star_density(UBX_CREF(UbxParams) P, vec3 dg) {
    float D = P.stars2.z;  // distance to which the faintest resolved stars are seen
    float h = P.stars2.w;  // stellar scale height
    float x = max(abs(dg.z), 1e-4);
    float a = D * x / h;
    float col = a < 1e-3 ? D : (h / x) * (1.0 - exp(-a));
    return col * P.stars2.y;
}

// Temperature from the spectral-class mix of stars to ~mag 9 (Hipparcos-like).
UBX_FN float ubx_star_temperature(float r, float r2) {
    float lo;
    float hi;
    if (r < 0.10)      { lo = 10000.0; hi = 30000.0; }  // B
    else if (r < 0.32) { lo = 7500.0;  hi = 10000.0; }  // A
    else if (r < 0.51) { lo = 6000.0;  hi = 7500.0; }   // F
    else if (r < 0.65) { lo = 5200.0;  hi = 6000.0; }   // G
    else if (r < 0.96) { lo = 3700.0;  hi = 5200.0; }   // K (mostly giants at these magnitudes)
    else               { lo = 2600.0;  hi = 3700.0; }   // M
    return lo * pow(hi / lo, r2);
}

UBX_FN vec3 ubx_stars_face(UBX_CREF(UbxParams) P, vec3 dg, int f) {
    vec3 n;
    vec3 U;
    vec3 V;
    ubx_cube_face(f, n, U, V);
    float c = dot(dg, n);
    vec3 acc = vec3(0.0);
    if (c < 0.3) return acc;  // the PSF never reaches this face
    float G = P.stars2.x;
    int Gi = int(G);
    float pu = dot(dg, U) / c;
    float pv = dot(dg, V) / c;
    int ci = int(floor((pu + 1.0) * 0.5 * G));
    int cj = int(floor((pv + 1.0) * 0.5 * G));
    if (ci < -1 || cj < -1 || ci > Gi || cj > Gi) return acc;

    float sigma = P.render.w;
    float inv2s2 = 0.5 / (sigma * sigma);
    float norm = 1.0 / (UBX_TWO_PI * sigma * sigma);
    float cutoff = 16.0 * sigma * sigma;
    float mlim = P.stars.x;
    float slope = P.stars.z;
    float perSr = P.stars.y * pow(10.0, slope * (mlim - 6.5));
    float cell = 2.0 / G;

    for (int dj = -1; dj <= 1; ++dj) {
        for (int di = -1; di <= 1; ++di) {
            int i = ci + di;
            int j = cj + dj;
            if (i < 0 || j < 0 || i >= Gi || j >= Gi) continue;
            float u0 = -1.0 + float(i) * cell;
            float v0 = -1.0 + float(j) * cell;
            float uc = u0 + 0.5 * cell;
            float vc = v0 + 0.5 * cell;
            float r2c = 1.0 + uc * uc + vc * vc;
            float omega = cell * cell / (r2c * sqrt(r2c));
            vec3 cdir = normalize(n + U * uc + V * vc);
            float lambda = perSr * omega * ubx_star_density(P, cdir);

            uint rng = ubx_hash4(P.seed.z, uint(f), uint(i), uint(j));
            // Poisson sample by inversion
            float pk = exp(-lambda);
            float cdf = pk;
            float r0 = ubx_rand(rng);
            int count = 0;
            while (r0 > cdf && count < UBX_MAX_STARS_PER_CELL) {
                count += 1;
                pk *= lambda / float(count);
                cdf += pk;
            }
            for (int k = 0; k < count; ++k) {
                float su = u0 + cell * ubx_rand(rng);
                float sv = v0 + cell * ubx_rand(rng);
                float rm = max(ubx_rand(rng), 1e-7);
                float rt = ubx_rand(rng);
                float rt2 = ubx_rand(rng);
                vec3 sdir = normalize(n + U * su + V * sv);
                vec3 dd = dg - sdir;
                float th2 = dot(dd, dd);
                if (th2 > cutoff) continue;
                float mag = max(mlim + log(rm) / (slope * 2.30258509), P.stars.w);
                float E = UBX_MAG0_LUX * pow(10.0, -0.4 * mag);
                acc += ubx_blackbody_rgb(ubx_star_temperature(rt, rt2)) * (E * norm * exp(-th2 * inv2s2));
            }
        }
    }
    return acc;
}

// Radiance (cd/m^2) of resolved stars toward galactic direction dg.
UBX_FN vec3 ubx_stars_radiance(UBX_CREF(UbxParams) P, vec3 dg) {
    vec3 L = vec3(0.0);
    for (int f = 0; f < 6; ++f) L += ubx_stars_face(P, dg, f);
    return L;
}

UBX_NS_END

#endif
