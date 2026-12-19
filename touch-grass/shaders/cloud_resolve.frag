#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Temporal accumulation of the clouds (cloud_res). inColor = this frame's march, sceneHDR = last frame's result.
// The clouds are kilometres away, so they reproject like the sky: by the camera's rotation (the direction's
// position in last frame's view). The history is clamped to this frame's 3x3 neighbourhood, so moving clouds and
// a turning camera don't ghost. cld3.w = history weight (0 = no accumulation, or no valid history yet).
#define history sceneHDR
void main() {
  vec4 cur = texture(inColor, vUV);
  float w = u.cld3.w;
  if (w <= 0.0) { outC = cur; return; }
  vec3 d = normalize(viewRay(vUV));
  vec4 pc = u.prevViewProj * vec4(d, 0.0);
  if (pc.w <= 1e-4) { outC = cur; return; }
  vec2 puv = warpNdc(pc.xy / pc.w) * 0.5 + 0.5;
  if (any(lessThan(puv, vec2(0.0))) || any(greaterThan(puv, vec2(1.0)))) { outC = cur; return; }
  vec2 t = 1.0 / vec2(textureSize(inColor, 0));
  vec4 mn = cur, mx = cur;
  for (int j = -1; j <= 1; j++)
    for (int i = -1; i <= 1; i++) {
      vec4 s = texture(inColor, vUV + vec2(i, j) * t);
      mn = min(mn, s); mx = max(mx, s);
    }
  vec4 h = clamp(texture(history, puv), mn, mx);
  outC = mix(cur, h, w);
}
