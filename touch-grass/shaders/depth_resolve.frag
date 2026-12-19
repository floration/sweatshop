#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// ---- Stage 5: depth resolve ---------------------------------------------------------------------------------------
// Vulkan 1.0 can't resolve an MSAA depth buffer, so this pass does: it reads every sample of the D32 reverse-Z
// depth, keeps the nearest one (no averaging across an edge: a pixel is either the blade or what's behind it) and
// stores linear view depth in metres. With the infinite reverse-Z projection, device depth = near / view depth.
layout(set = 1, binding = 0) uniform sampler2DMS depthMS;
layout(location = 0) in vec2 vUV;
layout(location = 0) out float outDepth;
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  int n = textureSamples(depthMS);
  float d = 0.0;
  for (int i = 0; i < n; i++) d = max(d, texelFetch(depthMS, p, i).r);
  outDepth = d > 1e-7 ? min(u.tm.w / d, 1e5) : 1e5;
}
