#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Stage 4 for pixels that hit nothing: the sky itself, with an HDR sun disc (bright enough for later bloom/flares).
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 outC;
layout(location = 1) out vec2 outVel;
void main() {
  vec3 d = normalize(u.camFwd.xyz + u.camRight.xyz * (vNdc.x * u.camRight.w) - u.camUp.xyz * (vNdc.y * u.camUp.w));
  vec3 c = skyColor(d);
  float s = dot(d, u.sunDir.xyz);
  c += u.sunCol.rgb * u.sunDir.w * smoothstep(0.99965, 0.9998, s) * 40.0;
  outC = vec4(c, 1.0);
  // the sky is infinitely far away: only camera rotation moves it
  outVel = motionVector(u.viewProj * vec4(d, 0.0), u.prevViewProj * vec4(d, 0.0));
}
