#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// The 100 x 100 m field: one quad.
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec4 vCur;
layout(location = 2) out vec4 vPrev;
void main() {
  const vec2 c[6] = vec2[](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));
  vec2 p = c[gl_VertexIndex] * u.gE.w;
  vPos = vec3(p.x, 0.0, p.y);
  gl_Position = u.viewProj * vec4(vPos, 1.0);
  vCur = gl_Position;
  vPrev = u.prevViewProj * vec4(vPos, 1.0);
}
