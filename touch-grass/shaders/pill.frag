#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(push_constant) uniform PC { vec4 pos; vec4 col; vec4 size; } pc;
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec3 vLocal;
layout(location = 0) out vec4 outC;
void main() {
  vec3 N = normalize(vN);
  vec3 alb = pc.col.rgb;
  float r = pc.size.x;
  // a dark visor band at eye height on the front, so you can tell which way a pill faces
  vec3 ln = normalize(vLocal);
  bool visor = vLocal.z > 0.0 && vLocal.y > pc.size.y * 0.5 - r * 1.25 && vLocal.y < pc.size.y * 0.5 - r * 0.55 && abs(vLocal.x) < r * 0.75;
  float rough = 0.55;
  if (visor) { alb = vec3(0.02, 0.025, 0.03); rough = 0.15; }
  vec3 L = u.sunDir.xyz, V = normalize(u.camPos.xyz - vPos), H = normalize(L + V);
  vec3 sun = u.sunCol.rgb * u.sunDir.w;
  float nl = max(dot(N, L), 0.0);
  float a2 = pow(rough, 4.0);
  float nh = max(dot(N, H), 0.0), dd = nh * nh * (a2 - 1.0) + 1.0;
  float spec = a2 / (3.14159 * dd * dd) * nl * (0.04 + 0.96 * pow(1.0 - max(dot(H, V), 0.0), 5.0));
  vec3 amb = mix(BELOW * 0.6, ZENITH * 1.3 + HORIZON * 0.3, N.y * 0.5 + 0.5) * u.sunCol.w;
  float groundAo = mix(0.55, 1.0, smoothstep(0.0, 0.5, vPos.y - pc.pos.y));
  vec3 c = alb * (sun * nl + amb) * groundAo + sun * spec;
  c = applyFog(c, vPos);
  outC = vec4(tonemap(c), 1.0);
}
