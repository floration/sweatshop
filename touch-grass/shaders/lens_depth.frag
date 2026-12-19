#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "lens_common.glsl"
// Stage 6 aux: the linear depth buffer pushed through the same lens mapping, so stages after the lens read depth
// that lines up with the picture. Only runs when a later pass reads depth (the render graph culls it otherwise).
// (writes post_common's outC; only .r lands in the R32F target)
void main() {
  LensSample s = lensMap(vUV, 1.0);
  outC = vec4(s.valid > 0.0 ? depthAt(s.uv) : 1e5);
}
