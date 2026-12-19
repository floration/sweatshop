#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "lens_common.glsl"
// Stage 6 aux: the velocity buffer through the lens. Motion in the scene render becomes motion on the output by
// the inverse of the lens mapping's local Jacobian (finite differences over one output pixel). Only runs when a
// later pass reads velocity.
// (writes post_common's outC; only .rg lands in the RG16F target)
void main() {
  vec2 px = 1.0 / u.fogP.yz;
  LensSample s0 = lensMap(vUV, 1.0);
  vec2 sx = lensMap(vUV + vec2(px.x, 0.0), 1.0).uv, sy = lensMap(vUV + vec2(0.0, px.y), 1.0).uv;
  mat2 J = mat2((sx - s0.uv) / px.x, (sy - s0.uv) / px.y);
  vec2 vs = velocityAt(s0.uv);
  float det = determinant(J);
  vec2 vo = abs(det) > 1e-10 ? inverse(J) * vs : vec2(0.0);
  outC = vec4(vo * s0.valid, 0.0, 0.0);
}
