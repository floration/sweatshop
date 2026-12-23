// Top-level environment evaluation: radiance arriving at the observer from a
// direction, combining planet + atmosphere, the sun, the galaxy and resolved stars.
//
// This is the single entry point the CPU baker and the GPU shaders call.
#ifndef UBX_CORE_SKY_H
#define UBX_CORE_SKY_H
#include "atmosphere.h"
#include "galaxy.h"
#include "stars.h"

UBX_NS_BEGIN

// Layers can be toggled for debugging / compositing.
#define UBX_LAYER_ATMOSPHERE 1u
#define UBX_LAYER_SUN 2u
#define UBX_LAYER_GALAXY 4u
#define UBX_LAYER_STARS 8u
#define UBX_LAYER_GROUND 16u
#define UBX_LAYER_ALL 31u

// Sun disk radiance with limb darkening (u = 0.6), normalised so the disk
// integrates to the given illuminance.
UBX_FN vec3 ubx_sun_disk(UBX_CREF(UbxParams) P, vec3 dir) {
    vec3 sunDir = vec3(P.sunDir.x, P.sunDir.y, P.sunDir.z);
    float r = P.sunDir.w;
    float c = dot(dir, sunDir);
    float cr = cos(r);
    if (c < cr) return vec3(0.0);
    float th = acos(min(c, 1.0));
    float x = th / r;
    float muL = sqrt(max(1.0 - x * x, 0.0));
    float limb = (1.0 - 0.6 * (1.0 - muL)) / (1.0 - 0.6 / 3.0);
    float omega = UBX_TWO_PI * (1.0 - cr);
    return vec3(P.sunIlluminance.x, P.sunIlluminance.y, P.sunIlluminance.z) * (limb / omega);
}

// Radiance (cd/m^2, linear sRGB) seen from the observer looking along unit dir
// (local frame, +Y up).
UBX_FN vec3 ubx_sky_layers(UBX_CREF(UbxParams) P, vec3 dir, uint layers) {
    vec3 ro = vec3(0.0, P.observer.y + P.observer.x, 0.0);
    vec3 L = vec3(0.0);
    vec3 T = vec3(1.0);
    float ground = 0.0;
    vec3 groundPos = vec3(0.0);

    if (P.observer.z > P.observer.y) {
        UbxAtmoResult a = ubx_atmosphere(P, ro, dir);
        if ((layers & UBX_LAYER_ATMOSPHERE) != 0u) L += a.radiance;
        T = a.transmittance;
        ground = a.hitGround;
        groundPos = a.groundPos;
    } else {
        vec2 g = ubx_ray_sphere(ro, dir, P.observer.y);
        if (g.x > 0.0) {
            ground = 1.0;
            groundPos = ro + dir * g.x;
        }
    }

    if (ground > 0.5) {
        if ((layers & UBX_LAYER_GROUND) != 0u) L += T * ubx_ground_radiance(P, groundPos);
        return L;
    }

    vec3 space = vec3(0.0);
    if ((layers & UBX_LAYER_SUN) != 0u) space += ubx_sun_disk(P, dir);
    vec3 dg = ubx_to_galactic(P, dir);
    if ((layers & UBX_LAYER_GALAXY) != 0u) space += ubx_galaxy_radiance(P, dg);
    if ((layers & UBX_LAYER_STARS) != 0u) space += ubx_stars_radiance(P, dg);
    return L + T * space;
}

UBX_FN vec3 ubx_sky(UBX_CREF(UbxParams) P, vec3 dir) { return ubx_sky_layers(P, dir, UBX_LAYER_ALL); }

// Equirectangular mapping shared by bakers: u in [0,1) -> azimuth, v in [0,1] -> polar (top = +Y).
UBX_FN vec3 ubx_equirect_dir(float u, float v) {
    float phi = (u - 0.5) * UBX_TWO_PI;
    float theta = v * UBX_PI;
    float st = sin(theta);
    return vec3(st * sin(phi), cos(theta), -st * cos(phi));
}

UBX_NS_END

#endif
