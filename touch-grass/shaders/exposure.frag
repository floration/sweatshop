#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 9: exposure & white balance (HDR in, HDR out) ---------------------------------------------------------
// The picture gain the exposure triangle works out to (shutter x aperture x ISO, chosen by the auto exposure or
// set by hand, src/camera.h) and the white balance gains (auto or wb_temp / wb_tint). The sensor already
// collected the matching number of photons, so a darker scene pushed up here is a noisier one.
void main() {
  vec3 c = texture(inColor, vUV).rgb;
  c *= u.post0.x * u.post0.yzw;
  outC = vec4(c, 1.0);
}
