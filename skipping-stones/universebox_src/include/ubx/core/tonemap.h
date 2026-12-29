// Display transform shared by the viewer and the preview writer.
// Not part of the physical pipeline: bakes stay linear and absolute.
#ifndef UBX_CORE_TONEMAP_H
#define UBX_CORE_TONEMAP_H
#include "color.h"

UBX_NS_BEGIN

// Photographic exposure (Lagarde & de Rousiers 2014): EV100 -> radiance scale.
UBX_FN float ubx_exposure_scale(float ev100) { return 1.0 / (1.2 * exp2(ev100)); }

// ACES filmic approximation (Narkowicz 2015) applied per channel, with a hue
// preserving blend so saturated stars and H-alpha don't skew toward primaries.
UBX_FN vec3 ubx_aces(vec3 x) {
    vec3 a = x * (x * 2.51 + vec3(0.03));
    vec3 b = x * (x * 2.43 + vec3(0.59)) + vec3(0.14);
    return clamp(a / b, 0.0, 1.0);
}

UBX_FN vec3 ubx_tonemap(vec3 L, float ev100) {
    vec3 x = max(L * ubx_exposure_scale(ev100), 0.0);
    vec3 perChannel = ubx_aces(x);
    float lum = ubx_luminance(x);
    float lumMapped = ubx_luminance(ubx_aces(vec3(lum)));
    vec3 huePreserve = lum > 0.0 ? clamp(x * (lumMapped / lum), 0.0, 1.0) : vec3(0.0);
    return mix(perChannel, huePreserve, 0.5);
}

UBX_FN float ubx_srgb_oetf(float c) {
    return c <= 0.0031308 ? 12.92 * c : 1.055 * pow(c, 1.0 / 2.4) - 0.055;
}

UBX_FN vec3 ubx_srgb_encode(vec3 c) { return vec3(ubx_srgb_oetf(c.x), ubx_srgb_oetf(c.y), ubx_srgb_oetf(c.z)); }

UBX_NS_END

#endif
