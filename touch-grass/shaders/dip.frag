#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 10: digital image processing (HDR in, display-referred out) -------------------------------------------
// The camera's processing: for now its tone curve (ACES filmic fit), which takes scene radiance to a 0..1 image.
// Planned: noise reduction, sharpening / unsharp mask, local tone mapping, the camera's colour matrix.
vec3 toneCurve(vec3 c) {
  return clamp((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0);
}
void main() {
  vec3 c = texture(inColor, vUV).rgb;
  outC = vec4(toneCurve(c), 1.0);
}
