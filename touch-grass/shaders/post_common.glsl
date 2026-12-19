// The fullscreen post-processing framework, shared by stages 6-12. Each post effect is one fragment shader run over
// a fullscreen triangle (post.vert). It reads the previous effect's image (inColor) and writes its own; the render
// graph hands it fresh RGBA16F targets and recycles them. Besides the chain image, every effect can read the stage 5
// buffers (bound only if the effect asks for them in POST_FX, main.cpp):
//   sceneDepth     R32F  linear view depth in metres (along the view axis), sky = 1e5
//   sceneVelocity  RG16F motion in UV units, current minus previous
//   sceneHDR       RGBA16F the untouched scene radiance, before any post effect
#include "common.glsl"
layout(set = 1, binding = 0) uniform sampler2D inColor;
layout(set = 1, binding = 1) uniform sampler2D sceneDepth;
layout(set = 1, binding = 2) uniform sampler2D sceneVelocity;
layout(set = 1, binding = 3) uniform sampler2D sceneHDR;
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outC;

vec2 texel() { return 1.0 / u.fogP.yz; }
float luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
float depthAt(vec2 uv) { return texture(sceneDepth, uv).r; }
vec2 velocityAt(vec2 uv) { return texture(sceneVelocity, uv).rg; }
// World-space direction through a screen position (not normalised: its forward component is 1).
vec3 viewRay(vec2 uv) {
  vec2 ndc = uv * 2.0 - 1.0;
  return u.camFwd.xyz + u.camRight.xyz * (ndc.x * u.camRight.w) - u.camUp.xyz * (ndc.y * u.camUp.w);
}
vec3 worldPosAt(vec2 uv) { return u.camPos.xyz + viewRay(uv) * depthAt(uv); }
float distanceAt(vec2 uv) { return length(viewRay(uv)) * depthAt(uv); }
