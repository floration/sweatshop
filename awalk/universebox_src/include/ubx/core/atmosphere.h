// Planetary atmosphere: single scattering by ray marching (Rayleigh, Mie, ozone)
// plus an analytic multiple-scattering term and an airglow emission layer.
//
// Coordinates: metres, origin at the planet centre, observer on +Y.
// Integration follows Hillaire 2020 ("A Scalable and Production Ready Sky and
// Atmosphere Rendering Technique"): energy-conserving per-segment integration
// of in-scattering against extinction.
#ifndef UBX_CORE_ATMOSPHERE_H
#define UBX_CORE_ATMOSPHERE_H
#include "color.h"
#include "integrate.h"
#include "params.h"

UBX_NS_BEGIN

// Returns (tNear, tFar) of a ray/sphere hit; tFar < 0 means no hit in front.
// Written to avoid the catastrophic cancellation of the textbook quadratic at
// planetary radii in 32-bit floats (|ro|^2 ~ 4e13 for Earth).
UBX_FN vec2 ubx_ray_sphere(vec3 ro, vec3 rd, float radius) {
    float b = dot(ro, rd);
    vec3 q = ro - rd * b;  // closest point of the ray line to the centre
    float lq = length(q);
    float disc = (radius - lq) * (radius + lq);
    if (disc < 0.0) return vec2(-1.0, -1.0);
    float s = sqrt(disc);
    float lo = length(ro);
    float c = (lo - radius) * (lo + radius);
    // stable roots: the one without cancellation directly, the other via c = t0 * t1
    if (b < 0.0) {
        float tFar = -b + s;
        return vec2(c / tFar, tFar);
    }
    float tNear = -b - s;
    float tOther = abs(tNear) > 1e-20 ? c / tNear : -b + s;
    return vec2(min(tNear, tOther), max(tNear, tOther));
}

struct UbxAtmoSample {
    vec3 scatterR;   // Rayleigh scattering coefficient (1/m)
    float scatterM;  // Mie scattering coefficient (1/m)
    vec3 extinction; // total extinction (1/m)
};

UBX_FN UbxAtmoSample ubx_atmo_sample(UBX_CREF(UbxParams) P, float h) {
    h = max(h, 0.0);
    float dR = exp(-h / P.rayleigh.w);
    float dM = exp(-h / P.mie.z);
    float dO = max(0.0, 1.0 - abs(h - P.ozone.w) / P.atmoMisc.x);
    UbxAtmoSample s;
    s.scatterR = vec3(P.rayleigh.x, P.rayleigh.y, P.rayleigh.z) * dR;
    s.scatterM = P.mie.x * dM;
    s.extinction = s.scatterR + vec3(P.mie.x + P.mie.y) * dM + vec3(P.ozone.x, P.ozone.y, P.ozone.z) * dO;
    return s;
}

UBX_FN float ubx_phase_rayleigh(float mu) { return 3.0 / (16.0 * UBX_PI) * (1.0 + mu * mu); }

// Cornette-Shanks phase function (a normalised, better-behaved Henyey-Greenstein).
UBX_FN float ubx_phase_mie(float mu, float g) {
    float g2 = g * g;
    float k = 3.0 / (8.0 * UBX_PI) * (1.0 - g2) / (2.0 + g2);
    return k * (1.0 + mu * mu) / pow(max(1.0 + g2 - 2.0 * g * mu, 1e-6), 1.5);
}

// Transmittance from point p (planet-centred) toward direction l, to the top of the atmosphere.
UBX_FN vec3 ubx_transmittance(UBX_CREF(UbxParams) P, vec3 p, vec3 l) {
    float Rg = P.observer.y;
    float Rt = P.observer.z;
    vec2 g = ubx_ray_sphere(p, l, Rg * 0.9999);
    if (g.x > 0.0) return vec3(0.0);
    vec2 a = ubx_ray_sphere(p, l, Rt);
    if (a.y <= 0.0) return vec3(1.0);
    float tEnd = a.y;
    float tStart = max(a.x, 0.0);
    int n = int(P.render.y);
    float dt = (tEnd - tStart) / float(n);
    vec3 od = vec3(0.0);
    for (int i = 0; i < n; ++i) {
        vec3 q = p + l * (tStart + (float(i) + 0.5) * dt);
        od += ubx_atmo_sample(P, length(q) - Rg).extinction * dt;
    }
    return exp(-od);
}

// Cheap vertical optical depth from altitude h to space (analytic exponentials).
UBX_FN vec3 ubx_vertical_od(UBX_CREF(UbxParams) P, float h) {
    h = max(h, 0.0);
    vec3 r = vec3(P.rayleigh.x, P.rayleigh.y, P.rayleigh.z) * (P.rayleigh.w * exp(-h / P.rayleigh.w));
    vec3 m = vec3((P.mie.x + P.mie.y) * P.mie.z * exp(-h / P.mie.z));
    vec3 o = vec3(P.ozone.x, P.ozone.y, P.ozone.z) * (h < P.ozone.w + P.atmoMisc.x ? P.atmoMisc.x : 0.0);
    return r + m + o;
}

// Multiple scattering, folded into an isotropic source term.
// Hillaire 2020 shows the infinite scattering series is well approximated by
// an isotropic source proportional to the sunlight reaching the point, scaled
// by 1 / (1 - f_ms) where f_ms is the fraction of energy re-scattered per
// order. We estimate f_ms from the vertical optical depth of the whole column
// rather than integrating it into a LUT; the LUT version arrives with planets.
UBX_FN vec3 ubx_multiscatter_gain(UBX_CREF(UbxParams) P) {
    vec3 tau = ubx_vertical_od(P, 0.0);
    vec3 f = vec3(1.0) - exp(-tau * 1.6);
    return f / max(vec3(1.0) - f * 0.85, 1e-3) * (UBX_INV_4PI * P.atmoMisc.y);
}

// Approximate horizontal skylight illuminance factor (fraction of TOA sun
// illuminance) for a surface whose normal makes cosS with the sun.
UBX_FN vec3 ubx_skylight_factor(UBX_CREF(UbxParams) P, float cosS) {
    vec3 tau = ubx_vertical_od(P, 0.0);
    float g = clamp(cosS, 0.0, 1.0) * 0.95 + 0.05 * exp(min(cosS, 0.0) * 35.0);
    return (vec3(1.0) - exp(-tau)) * g;
}

// Airglow volume emission (cd/m^2 per metre), a ~10 km thick layer near 95 km.
UBX_FN vec3 ubx_airglow(UBX_CREF(UbxParams) P, float h) {
    float x = (h - 95000.0) / 9000.0;
    float e = P.atmoMisc.z * exp(-x * x) / (9000.0 * 1.7724539);
    // OI 557.7 nm green line dominates; Na and OH add some warmth.
    return vec3(0.55, 1.0, 0.45) * (e / 0.8459);
}

struct UbxAtmoResult {
    vec3 radiance;       // in-scattered + emitted radiance along the ray (cd/m^2)
    vec3 transmittance;  // transmittance of the whole segment
    float hitGround;     // 1 if the ray ends on the planet surface
    vec3 groundPos;      // planet-centred hit point if hitGround
};

UBX_FN UbxAtmoResult ubx_atmosphere(UBX_CREF(UbxParams) P, vec3 ro, vec3 rd) {
    UbxAtmoResult res;
    res.radiance = vec3(0.0);
    res.transmittance = vec3(1.0);
    res.hitGround = 0.0;
    res.groundPos = vec3(0.0);

    float Rg = P.observer.y;
    float Rt = P.observer.z;
    vec2 at = ubx_ray_sphere(ro, rd, Rt);
    if (at.y <= 0.0) return res;  // never enters the atmosphere
    float tStart = max(at.x, 0.0);
    float tEnd = at.y;
    vec2 gr = ubx_ray_sphere(ro, rd, Rg);
    if (gr.x > 0.0) {
        tEnd = gr.x;
        res.hitGround = 1.0;
        res.groundPos = ro + rd * gr.x;
    }

    vec3 sunDir = vec3(P.sunDir.x, P.sunDir.y, P.sunDir.z);
    vec3 E = vec3(P.sunIlluminance.x, P.sunIlluminance.y, P.sunIlluminance.z);
    float mu = dot(rd, sunDir);
    float phR = ubx_phase_rayleigh(mu);
    float phM = ubx_phase_mie(mu, P.mie.w);
    vec3 msGain = ubx_multiscatter_gain(P);

    int n = int(P.render.x);
    float len = tEnd - tStart;
    float tPrev = tStart;
    vec3 T = vec3(1.0);
    vec3 L = vec3(0.0);
    for (int i = 0; i < n; ++i) {
        // quadratic distribution: dense near the viewer where density is highest
        float f = (float(i) + 1.0) / float(n);
        float t = tStart + len * f * f;
        float dt = t - tPrev;
        float tm = tPrev + 0.5 * dt;
        tPrev = t;

        vec3 p = ro + rd * tm;
        float r = length(p);
        float h = r - Rg;
        UbxAtmoSample s = ubx_atmo_sample(P, h);
        vec3 tSun = ubx_transmittance(P, p, sunDir);
        vec3 scatter = (s.scatterR * phR + vec3(s.scatterM * phM)) * tSun * E;
        vec3 ms = (s.scatterR + vec3(s.scatterM)) * msGain * tSun * E;
        vec3 source = scatter + ms + ubx_airglow(P, h);

        // integrate the source over the segment against its own extinction
        L += ubx_segment_inscatter(T, source, s.extinction, dt);
        T *= exp(-s.extinction * dt);
    }
    res.radiance = L;
    res.transmittance = T;
    return res;
}

// Radiance leaving a Lambertian ground point toward the viewer (before the
// view-path transmittance, which the caller applies).
UBX_FN vec3 ubx_ground_radiance(UBX_CREF(UbxParams) P, vec3 groundPos) {
    vec3 n = normalize(groundPos);
    vec3 sunDir = vec3(P.sunDir.x, P.sunDir.y, P.sunDir.z);
    vec3 E = vec3(P.sunIlluminance.x, P.sunIlluminance.y, P.sunIlluminance.z);
    float cosS = dot(n, sunDir);
    vec3 direct = E * ubx_transmittance(P, groundPos + n * 1.0, sunDir) * max(cosS, 0.0);
    vec3 sky = E * ubx_skylight_factor(P, cosS);
    return (direct + sky) * (P.observer.w * UBX_INV_PI);
}

UBX_NS_END

#endif
