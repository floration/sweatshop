#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 outC;
void main() {
  vec3 d = normalize(u.camFwd.xyz + u.camRight.xyz * (vNdc.x * u.camRight.w) - u.camUp.xyz * (vNdc.y * u.camUp.w));
  vec3 c = skyColor(d);
  float s = dot(d, u.sunDir.xyz);
  c += u.sunCol.rgb * smoothstep(0.99965, 0.9998, s) * 30.0;
  outC = vec4(tonemap(c), 1.0);
}
