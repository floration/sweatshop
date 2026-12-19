#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "lighting.glsl"
layout(push_constant) uniform PC { vec4 pos; vec4 col; vec4 size; vec4 prev; } pc;
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec3 vLocal;
layout(location = 3) in vec4 vCur;
layout(location = 4) in vec4 vPrev;
layout(location = 0) out vec4 outC;
layout(location = 1) out vec2 outVel;
void main() {
  float r = pc.size.x;
  Surface s = surfaceDefault(pc.col.rgb, normalize(vN));
  s.rough = 0.55;
  // a dark glossy visor band at eye height on the front, so you can tell which way a pill faces
  bool visor = vLocal.z > 0.0 && vLocal.y > pc.size.y * 0.5 - r * 1.25 && vLocal.y < pc.size.y * 0.5 - r * 0.55 && abs(vLocal.x) < r * 0.75;
  if (visor) { s.albedo = vec3(0.02, 0.025, 0.03); s.rough = 0.15; }
  s.ao = mix(0.55, 1.0, smoothstep(0.0, 0.5, vPos.y - pc.pos.y));
  outC = vec4(shadeScene(s, vPos), 1.0);
  outVel = motionVector(vCur, vPrev);
}
