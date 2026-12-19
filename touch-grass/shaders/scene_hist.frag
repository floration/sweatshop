#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 5 -> next frame: the finished HDR scene (glass included) and its linear depth, packed at half resolution
// (rgb radiance, a depth). From each 2x2 block the nearest sample with its own colour, so the depth and the
// colour always belong to the same surface (no averaged depths floating between a pill and the lawn behind it).
// Read next frame by contact shadows and reflections (lighting.glsl) and this frame by the GI pass (gi.frag).
void main() {
  ivec2 sz = textureSize(sceneDepth, 0);
  ivec2 p = ivec2(floor(vUV * vec2(sz) - 0.5));
  float best = 1e9; vec3 col = vec3(0.0);
  for (int i = 0; i < 4; i++) {
    ivec2 q = clamp(p + ivec2(i & 1, i >> 1), ivec2(0), sz - 1);
    float d = texelFetch(sceneDepth, q, 0).r;
    if (d < best) { best = d; col = texelFetch(inColor, q, 0).rgb; }
  }
  outC = vec4(min(col, vec3(6e4)), min(best, 6e4));   // RGBA16F: the sky (1e5) stays > 5e4
}
