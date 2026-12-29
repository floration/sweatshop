// Numerically stable building blocks for volume integration.
#ifndef UBX_CORE_INTEGRATE_H
#define UBX_CORE_INTEGRATE_H
#include "lang.h"

UBX_NS_BEGIN

// (1 - exp(-x)) / x, accurate for tiny x where the direct form loses all
// precision in 32-bit floats (thin upper atmosphere, dust-free sightlines).
UBX_FN float ubx_one_minus_exp_over_x(float x) {
    if (x < 1e-3) return 1.0 - x * (0.5 - x * (1.0 / 6.0));
    return (1.0 - exp(-x)) / x;
}

UBX_FN vec3 ubx_one_minus_exp_over_x(vec3 x) {
    return vec3(ubx_one_minus_exp_over_x(x.x), ubx_one_minus_exp_over_x(x.y), ubx_one_minus_exp_over_x(x.z));
}

// Contribution of a homogeneous segment with constant source S, extinction
// coefficient ext and length dt, seen through prior transmittance T:
//   T * S * (1 - exp(-ext dt)) / ext
UBX_FN vec3 ubx_segment_inscatter(vec3 T, vec3 S, vec3 ext, float dt) {
    return T * S * ubx_one_minus_exp_over_x(ext * dt) * dt;
}

UBX_NS_END

#endif
