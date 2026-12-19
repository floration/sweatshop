#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 11: video compression simulation (display-referred in and out) ----------------------------------------
// Placeholder: passes the image through.
// Planned: RGB -> YCbCr with 4:2:0 chroma subsampling, 8x8 DCT block quantisation (blocking, ringing),
// 8-bit banding, bitrate starvation on motion, macroblock smearing / datamosh using the previous frame.
void main() {
  outC = vec4(texture(inColor, vUV).rgb, 1.0);
}
