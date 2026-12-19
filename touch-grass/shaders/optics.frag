#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 7: optical aberrations (HDR in, HDR out) --------------------------------------------------------------
// Placeholder: passes the image through.
// Planned: lateral and longitudinal chromatic aberration, barrel / pincushion distortion, coma, astigmatism,
// spherical aberration (softness toward the edges), purple fringing on high-contrast edges.
void main() {
  outC = vec4(texture(inColor, vUV).rgb, 1.0);
}
