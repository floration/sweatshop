#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec2 vUv; layout(location = 0) out vec4 oC;
void main() {
  vec4 p = U.ivp * vec4(vUv * 2. - 1., .5, 1.); vec3 d = normalize(p.xyz / p.w - U.cam.xyz); if (U.mode.x == 1.) d.y = abs(d.y); vec3 c = skyColor(d, U.mode.x < 1.5);
  if (U.mode.x > 1.5 && d.y < .02) { vec3 g = vec3(.075, .080, .062) * (textureLod(tSky, vec2(.5, .1), 0.).rgb * 2.2 + U.sunCol.rgb * U.sun.w * max(U.sun.y, 0.) * .35); c = mix(g, c, smoothstep(-.10, .02, d.y)); }   // the land, for what it throws back
  oC = vec4(c, 1.);
}
