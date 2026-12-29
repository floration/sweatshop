// Colour science helpers.
//
// Working space: linear Rec.709 / sRGB primaries, D65 white, *photometric*
// scale: the luminance of an RGB triple (ubx_luminance) is in cd/m^2 for
// radiance and lux for irradiance. This keeps the whole pipeline in physical
// units: sunlit sky ~1e4 cd/m^2, Milky Way ~1e-4 cd/m^2.
#ifndef UBX_CORE_COLOR_H
#define UBX_CORE_COLOR_H
#include "lang.h"

UBX_NS_BEGIN

UBX_FN float ubx_luminance(vec3 c) { return 0.2126 * c.x + 0.7152 * c.y + 0.0722 * c.z; }

UBX_FN vec3 ubx_xyz_to_rgb(vec3 c) {
    return vec3(3.2404542 * c.x - 1.5371385 * c.y - 0.4985314 * c.z,
                -0.9692660 * c.x + 1.8760108 * c.y + 0.0415560 * c.z,
                0.0556434 * c.x - 0.2040259 * c.y + 1.0572252 * c.z);
}

// Chromaticity of a blackbody (Planckian locus, Kim et al. 2002 cubic spline).
UBX_FN vec2 ubx_planck_xy(float T) {
    T = clamp(T, 1667.0, 25000.0);
    float iT = 1000.0 / T;  // scaled to keep float precision
    float iT2 = iT * iT;
    float iT3 = iT2 * iT;
    float x;
    if (T < 4000.0)
        x = -0.2661239 * iT3 - 0.2343589 * iT2 + 0.8776956 * iT + 0.179910;
    else
        x = -3.0258469 * iT3 + 2.1070379 * iT2 + 0.2226347 * iT + 0.240390;
    float x2 = x * x;
    float x3 = x2 * x;
    float y;
    if (T < 2222.0)
        y = -1.1063814 * x3 - 1.34811020 * x2 + 2.18555832 * x - 0.20219683;
    else if (T < 4000.0)
        y = -0.9549476 * x3 - 1.37418593 * x2 + 2.09137015 * x - 0.16748867;
    else
        y = 3.0817580 * x3 - 5.87338670 * x2 + 3.75112997 * x - 0.37001483;
    return vec2(x, y);
}

// Linear-sRGB colour of a blackbody of temperature T, normalised to luminance 1.
UBX_FN vec3 ubx_blackbody_rgb(float T) {
    vec2 xy = ubx_planck_xy(T);
    vec3 XYZ = vec3(xy.x / xy.y, 1.0, (1.0 - xy.x - xy.y) / xy.y);
    vec3 rgb = max(ubx_xyz_to_rgb(XYZ), 0.0);
    return rgb / max(ubx_luminance(rgb), 1e-6);
}

UBX_NS_END

#endif
