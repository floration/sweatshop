#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// The 100 x 100 m field: one quad. With a fisheye lens (angle-space scene render, see common.glsl) one big quad
// can't be bent per vertex, so it becomes a fullscreen quad and ground.frag finds the ground along each pixel's ray.
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec4 vCur;
layout(location = 2) out vec4 vPrev;
layout(location = 3) out vec2 vNdc;
void main() {
  const vec2 c[6] = vec2[](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));
  vNdc = c[gl_VertexIndex];
  if (sceneWarped()) {
    vPos = vec3(0.0); vCur = vec4(0.0); vPrev = vec4(0.0);
    gl_Position = vec4(vNdc, 0.5, 1.0);
    return;
  }
  vec2 p = c[gl_VertexIndex] * u.gE.w;
  vPos = vec3(p.x, 0.0, p.y);
  vCur = u.viewProj * vec4(vPos, 1.0);
  gl_Position = jitterClip(vCur);
  vPrev = u.prevViewProj * vec4(vPos, 1.0);
}
