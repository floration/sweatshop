// Galactic structure: stellar luminosity density and dust, and the diffuse
// (unresolved) starlight seen along a line of sight from inside the galaxy.
//
// Galactic frame: parsecs, origin at the galactic centre, +Z = north galactic
// pole. Model components (defaults tuned to the Milky Way):
//   * thin + thick exponential disks, smoothly truncated
//   * oblate exponential bulge
//   * logarithmic spiral arms carrying a young, blue population and extra dust
//   * clumpy dust (fBm in log space) giving rifts and dark lanes
//   * H-alpha glow from HII regions in the arms
#ifndef UBX_CORE_GALAXY_H
#define UBX_CORE_GALAXY_H
#include "color.h"
#include "integrate.h"
#include "noise.h"
#include "params.h"

UBX_NS_BEGIN

// Luminance (cd/m^2) of an isotropically emitting column of 1 Lsun/pc^2:
// Lsun luminous flux ~3.56e28 lm -> intensity 3.56e28 / 4pi = 2.83e27 cd per Lsun;
// spread over 1 pc^2 = 9.521e32 m^2 of projected area.
#define UBX_LSUN_PC2_TO_NITS 2.973e-6

UBX_FN vec3 ubx_to_galactic(UBX_CREF(UbxParams) P, vec3 d) {
    return vec3(dot(vec3(P.galBasisX.x, P.galBasisX.y, P.galBasisX.z), d),
                dot(vec3(P.galBasisY.x, P.galBasisY.y, P.galBasisY.z), d),
                dot(vec3(P.galBasisZ.x, P.galBasisZ.y, P.galBasisZ.z), d));
}

// Arm profile in [0,1]: 1 on an arm crest.
UBX_FN float ubx_arm_profile(UBX_CREF(UbxParams) P, vec3 p) {
    float R = max(length(vec2(p.x, p.y)), 1.0);
    float theta = atan(p.y, p.x);
    float s = (theta - log(R) / tan(P.galArms.y) - P.galArms2.x) * (P.galArms.x / UBX_TWO_PI);
    float q = fract(s) - 0.5;
    float w = P.galArms.w;
    float prof = exp(-0.5 * q * q / (w * w)) - exp(-0.125 / (w * w));
    // arms start outside the bar/bulge region
    return max(prof, 0.0) * smoothstep(2000.0, 4500.0, R);
}

struct UbxGalSample {
    vec3 emission;    // luminosity density, linear sRGB weighted (Lsun/pc^3, luminance-normalised colours)
    vec3 extinction;  // per parsec
};

// Pre-computed per-ray constants (colours) so the inner loop stays cheap.
struct UbxGalColors {
    vec3 disk;
    vec3 young;
    vec3 bulge;
    vec3 halpha;
};

UBX_FN UbxGalColors ubx_gal_colors(UBX_CREF(UbxParams) P) {
    UbxGalColors c;
    c.disk = ubx_blackbody_rgb(P.galDisk2.y);
    c.young = ubx_blackbody_rgb(P.galDisk2.z);
    c.bulge = ubx_blackbody_rgb(P.galBulge.w);
    // H-alpha (656.3 nm) plus a little H-beta / [OIII] that makes real HII regions pinkish
    c.halpha = vec3(1.0, 0.03, 0.12) / ubx_luminance(vec3(1.0, 0.03, 0.12));
    return c;
}

UBX_FN UbxGalSample ubx_galaxy_sample(UBX_CREF(UbxParams) P, UBX_CREF(UbxGalColors) C, vec3 p) {
    float R = length(vec2(p.x, p.y));
    float az = abs(p.z);
    float R0 = length(vec2(P.galObserver.x, P.galObserver.y));

    float trunc = 1.0 - smoothstep(P.galDisk2.w * 0.85, P.galDisk2.w * 1.15, R);
    float radial = exp(-(R - R0) / P.galDisk.x) * trunc;
    float thin = exp(-az / P.galDisk.y);
    float thick = P.galDisk.w * exp(-az / P.galDisk2.x);
    float arm = ubx_arm_profile(P, p);

    // old disk population
    float jDisk = P.galDisk.z * radial * (thin * (1.0 + 0.3 * P.galArms.z * arm) + thick);
    // young population concentrated in arms, thinner layer
    float jYoung = P.galDisk.z * radial * P.galArms2.y * exp(-az / (P.galDisk.y * 0.35)) * (0.15 + P.galArms.z * arm);
    // bulge
    float m = sqrt(R * R + (p.z / P.galBulge.y) * (p.z / P.galBulge.y));
    float jBulge = P.galBulge.z * exp(-m / P.galBulge.x);

    // dust: exponential disk, enhanced in arms, clumped by log-normal fBm
    float dust = P.galDust.z * 0.9210340 * exp(-(R - R0) / P.galDust.x) * exp(-az / P.galDust.y) * trunc;
    dust *= 1.0 + P.galDust2.y * arm;
    float clumpField = 0.0;
    if (dust > 1e-9) {
        clumpField = ubx_fbm3(P.seed.w, p / P.galDust2.x, 5, 2.03, 0.55);
        float k = 4.0 * P.galDust.w;
        dust *= exp(k * clumpField - 0.5 * (k * 0.22) * (k * 0.22));
    }

    // HII regions: ionised gas where young stars and dense gas coincide
    float hii = P.galArms2.z * jYoung * max(clumpField, 0.0) * 4.0;

    UbxGalSample s;
    s.emission = C.disk * jDisk + C.young * jYoung + C.bulge * jBulge + C.halpha * hii;
    // A_lambda / A_V for ~ 610 / 550 / 465 nm (Cardelli et al. 1989, R_V = 3.1)
    s.extinction = vec3(0.83, 1.0, 1.24) * dust;
    return s;
}

// Diffuse starlight + nebular emission along a ray from the observer, after dust.
// dg must be a unit direction in the galactic frame. Result in cd/m^2.
UBX_FN vec3 ubx_galaxy_radiance(UBX_CREF(UbxParams) P, vec3 dg) {
    UbxGalColors C = ubx_gal_colors(P);
    vec3 o = vec3(P.galObserver.x, P.galObserver.y, P.galObserver.z);
    float t0 = 0.5;
    float t1 = P.galObserver.w;
    int n = int(P.render.z);
    float ratio = t1 / t0;
    float tPrev = 0.0;
    vec3 T = vec3(1.0);
    vec3 L = vec3(0.0);
    for (int i = 0; i < n; ++i) {
        // geometric spacing resolves the local dust (rifts) and the distant bulge alike
        float t = t0 * pow(ratio, (float(i) + 1.0) / float(n));
        float dt = t - tPrev;
        float tm = tPrev + 0.5 * dt;
        tPrev = t;
        UbxGalSample s = ubx_galaxy_sample(P, C, o + dg * tm);
        // integrate the source over the segment against its own extinction
        L += ubx_segment_inscatter(T, s.emission, s.extinction, dt);
        T *= exp(-s.extinction * dt);
    }
    // L is a luminosity column (Lsun/pc^2) after extinction.
    return L * (UBX_LSUN_PC2_TO_NITS * P.galDust2.z);
}

UBX_NS_END

#endif
