#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec3 vW; layout(location = 1) in vec3 vN; layout(location = 2) in vec3 vO; layout(location = 3) in vec3 vON; layout(location = 4) flat in uvec4 vD; layout(location = 5) in vec4 vC; layout(location = 6) in float vWear; layout(location = 7) flat in int vI;
layout(location = 0) out vec4 oC;   // premultiplied: what is behind keeps showing through
void main() {
  vec3 V = normalize(U.cam.xyz - vW), N = normalize(vN); bool in_ = (vD.w & 1u) != 0u; int fl = int(I[vI].x.z);
  if (in_) N = normalize(N + .35 * (vec3(vnoise(vO.xy * 300. + vO.z * 171.), vnoise(vO.yz * 300. + 7.), vnoise(vO.zx * 300. + 3.)) - .5));   // conchoidal ripple on a fresh break
  if (dot(N, V) < 0.) N = -N; float nv = max(dot(N, V), 0.), F = .04 + .96 * pow(1. - nv, 5.); float thick = min(1. / (nv + .18), 4.);
  vec3 tint = pow(max(vC.rgb, vec3(.01)), vec3((in_ ? 1.5 : .55) * thick * .62)); if (in_) tint *= vec3(.80, .97, .90);
  vec3 back; if ((fl & 2) != 0) back = vec3(.30, .33, .36); else { vec4 c = U.vp * vec4(vW - N * .035 * (in_ ? 1.6 : 1.), 1.); vec2 uv = gl_FragCoord.xy * U.res.zw, off = clamp(c.xy / max(c.w, .01) * .5 + .5 - uv, vec2(-.09), vec2(.09)); back = textureLod(tScene, clamp(uv + off, vec2(.002), vec2(.998)), 0.).rgb; }
  vec3 L = U.sun.xyz, H = normalize(L + V); float sh = (fl & 2) != 0 ? 1. : shadowAt(vW, vec3(0., 1., 0.), gl_FragCoord.xy, true); vec3 sun = U.sun.w * vec3(1., .86, .66); float nh = max(dot(N, H), 0.), a = in_ ? .10 : .018, a2 = a * a, d = nh * nh * (a2 - 1.) + 1.; float sp = min(a2 / (PI * d * d) * .25 * F * 2.2, 60.);
  vec3 refl = envSpec(reflect(-V, N), in_ ? .22 : .02) * F; float k = .55; vec3 c = refl + sun * sp * sh + back * tint * k * (1. - F) + vC.rgb * envDiff(-N) * (in_ ? .16 : .05) + vC.rgb * sun * sh * .012 * max(dot(-N, L), 0.);
  float keep = (1. - k) * (1. - F) * dot(tint, vec3(.3, .5, .2)); if ((fl & 8) != 0) { float f = clamp(I[vI].x.w, 0., 1.), n1 = vnoise(vO * 9. + 3.) * .5 + vnoise(vO * 31.) * .3 + vnoise(vO * 97. + 11.) * .2, q = smoothstep(0., .45, f * 1.25 - n1 * .85) * .72; vec3 ice = mix(vec3(.60, .76, .88), vec3(.92, .96, 1.), vnoise(vO * 140.)) * (envDiff(N) + sun * sh * max(dot(N, L), 0.) / PI) * .85; c = mix(c, ice, q); keep *= 1. - q; }
  oC = vec4(c, 1. - keep);
}
