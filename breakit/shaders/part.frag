#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec2 vUv; layout(location = 1) flat in vec4 vC; layout(location = 2) flat in vec4 vM; layout(location = 3) in vec3 vW; layout(location = 4) flat in vec3 vL;
layout(location = 0) out vec4 oC;
void main() {
  int k = int(vM.x); float r = length(vUv), t = vM.y; float zs = U.mode.y / max(texelFetch(tDepth, ivec2(gl_FragCoord.xy), 0).r, 1e-6), zp = U.mode.y / gl_FragCoord.z; vec3 V = normalize(U.cam.xyz - vW);
  if (k == 0 || k == 2) {   // dust and smoke, or the burning kind
    if (r > 1.) discard; float n = fbm(vUv * 1.6 + vM.z * 37. + vec2(0., -t * .7)), n2 = fbm(vUv * 1.6 + vM.z * 37. + vec2(0., -t * .7) + U.sun.xz * .22); float d = smoothstep(1., .15, r + (n - .5) * 1.1) * smoothstep(-.15, .35, n * 1.5 - t * .75); float a = clamp(d * vC.a, 0., 1.); a *= clamp((zs - zp) / .25, 0., 1.) * smoothstep(.12, .6, zp);
    vec3 N = normalize(vec3(vUv, sqrt(max(0., 1. - r * r)))); vec3 X = normalize(cross(vec3(0., 1., 0.), V)), Y = cross(V, X); N = normalize(X * N.x + Y * N.y + V * N.z + (n2 - n) * U.sun.xyz * -1.5); float g = pow(max(dot(-V, U.sun.xyz), 0.), 4.);
    vec3 c = toLin(vC.rgb) * (vL * (clamp(dot(N, U.sun.xyz) * .5 + .5, 0., 1.) * .30 + g * .12) + envDiff(N) * .9);
    if (k == 2) { float heat = clamp(1.25 - t * 1.9 + (n - .5) * 1.3 - r * .35, 0., 1.); c = mix(c * .25, vec3(9., 3.1, .55) * heat * heat * 3. + vec3(6., 5., 3.) * pow(heat, 5.) * 3., smoothstep(.02, .3, heat)); a = clamp(a * 1.4, 0., 1.); }
    oC = vec4(c * a, a); return; }
  if (zs < zp) discard;
  if (k == 1) { float g = smoothstep(1., 0., abs(vUv.x)) * smoothstep(1., .5, abs(vUv.y)); oC = vec4(vC.rgb * vC.a * g, 0.); return; }
  if (k == 3) { float g = pow(max(0., 1. - r), 2.2); float st = 1. + .8 * sin(atan(vUv.y, vUv.x) * 7. + vM.z * 30.) * step(.5, vM.w); oC = vec4(vC.rgb * vC.a * g * st, 0.); return; }
  if (r > 1.) discard; vec3 X = normalize(cross(vec3(0., 1., 0.), V)), Y = cross(V, X), N = normalize(X * vUv.x + Y * vUv.y + V * sqrt(max(0., 1. - r * r)));   // a drop
  float clear = smoothstep(.45, .8, min(vC.r, min(vC.g, vC.b))), F = .03 + .35 * pow(1. - max(dot(N, V), 0.), 4.), back = pow(max(dot(-V, U.sun.xyz), 0.), 6.); vec3 body = toLin(vC.rgb) * (envDiff(N) * mix(.6, .30, clear) + vL * (.05 + .35 * back)); float lens = smoothstep(.2, -.9, vUv.y) * .5 + .5;   // water lights up at the far side of the drop and is see-through elsewhere
  vec3 c = body * mix(1., lens, clear) + envSpec(reflect(-V, N), .1) * F + vL * pow(max(dot(N, normalize(V + U.sun.xyz)), 0.), 120.) * .6; float a = vC.a * smoothstep(1., .55, r); oC = vec4(c * a, a * mix(.9, .28, clear));
}
