#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 9: exposure & white balance (HDR in, HDR out) ---------------------------------------------------------
// Exposure: a linear gain from the exposure_ev cvar (EV stops). White balance: per-channel gains worked out on the
// CPU from wb_temp (K) and wb_tint, like a camera's WB setting.
// Planned: auto exposure from a luminance histogram with eye adaptation, metering modes, shutter/aperture/ISO.
void main() {
  vec3 c = texture(inColor, vUV).rgb;
  c *= u.post0.x * u.post0.yzw;
  outC = vec4(c, 1.0);
}
