#version 450
#extension GL_GOOGLE_include_directive : enable
#include "bloom_common.glsl"
// Stage 10 bloom, going back up: this level's downsample (sceneHDR slot) + the coarser result (inColor) through a
// 3x3 tent. The sum over all levels is divided by the level count in dip.frag.
void main() {
  vec2 t = 1.0 / vec2(textureSize(inColor, 0));
  vec3 s = bt(vUV) * 4.0;
  s += (bt(vUV + vec2(-t.x, 0)) + bt(vUV + vec2(t.x, 0)) + bt(vUV + vec2(0, -t.y)) + bt(vUV + vec2(0, t.y))) * 2.0;
  s += bt(vUV + vec2(-t.x, -t.y)) + bt(vUV + vec2(t.x, -t.y)) + bt(vUV + vec2(-t.x, t.y)) + bt(vUV + vec2(t.x, t.y));
  outC = vec4(texture(sceneHDR, vUV).rgb + s / 16.0, 1.0);
}
