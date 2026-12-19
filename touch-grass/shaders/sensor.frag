#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 8: sensor simulation (HDR in, HDR out) ----------------------------------------------------------------
// Placeholder: passes the image through.
// Planned: Bayer colour filter array + demosaic, photon shot noise and read noise (ISO), full-well clipping
// and blooming, fixed-pattern noise / hot pixels, rolling shutter skew, motion blur from the shutter time.
void main() {
  outC = vec4(texture(inColor, vUV).rgb, 1.0);
}
