#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 7 depth of field, step 1 (at lens_dof_res): the image downsampled (4 taps) with each pixel's signed blur
// circle radius from the thin lens equation (cocAt, common.glsl) in alpha. The CoC is taken from the nearest of
// the 4 depths so a near edge doesn't get a background's blur.
void main() {
  vec2 t = 0.25 / (u.cam3.xy * u.cam0.w);   // a quarter of this pass's texel: the 4 taps cover it evenly
  vec3 c = vec3(0.0);
  float dmin = 1e9;
  for (int i = 0; i < 4; i++) {
    vec2 o = vec2((i & 1) == 0 ? -t.x : t.x, (i & 2) == 0 ? -t.y : t.y);
    c += texture(inColor, vUV + o).rgb;
    dmin = min(dmin, depthAt(vUV + o));
  }
  outC = vec4(c * 0.25, cocAtUV(vUV, dmin));
}
