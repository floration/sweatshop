#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "lake.glsl"
layout(set = 0, binding = 11) uniform sampler2D tRefl;
layout(location = 0) in vec3 vW; layout(location = 1) in float vY; layout(location = 0) out vec4 oC;
float lin(vec2 uv) { return U.mode.y / max(textureLod(tDepth, uv, 0.).r, 1e-6); }
void main() {
  vec2 uv = gl_FragCoord.xy * U.res.zw; vec3 V = U.cam.xyz - vW; float d = length(V); V /= d; vec2 px = dFdx(vW.xz), py = dFdy(vW.xz); float foot = min(max(length(px), length(py)), d * .6), fine = sqrt(length(px) * length(py));
  vec2 s, r; float lost; windWaves(vW.xz, mix(fine, foot, .45), s, lost); rings(vW.xz, r); s += r * exp(-fine * fine * 22.);
  // the finest skin of the water: only where wind touches it
  float A = U.wind.w > 0. ? gust(vW.xz) : 0.; { vec2 p = vW.xz * 9. - U.wind.xy * U.cam.w * 1.7; float e = .07, k = exp(-fine * 60.) * A * .035; float n0 = vnoise(p) + .5 * vnoise(p * 2.7 + U.cam.w); s += vec2(vnoise(p + vec2(e, 0.)) + .5 * vnoise((p + vec2(e, 0.)) * 2.7 + U.cam.w) - n0, vnoise(p + vec2(0., e)) + .5 * vnoise((p + vec2(0., e)) * 2.7 + U.cam.w) - n0) / e * k; }
  vec3 N = normalize(vec3(-s.x, 1., -s.y)); float nv = dot(N, V); if (nv < .02) { N = normalize(N + V * (.04 - nv)); nv = max(dot(N, V), .02); }
  // what is mirrored: the flat mirror picture, looked up where a tilted mirror would show it
  vec3 R = reflect(-V, N); R.y = abs(R.y) + .002; float spread = sqrt(lost) * .9; vec3 refl = vec3(0.); float j = ign(gl_FragCoord.xy); const int K = 14;
  for (int i = 0; i < K; i++) {
    float o = (float(i) + j) / float(K) * 2. - 1.; vec3 q = normalize(vec3(R.x, 0., R.z)) , t = normalize(R + vec3(0., 1., 0.) * o * spread * 1.6 + vec3(q.z, 0., -q.x) * o * spread * .3 * (i % 2 == 0 ? 1. : -1.)); t.y = abs(t.y); vec4 c = U.vp * vec4(t.x, -t.y, t.z, 0.); vec2 m = c.xy / c.w * .5 + .5; m.x = 1. - abs(1. - abs(m.x)); float in_ = c.w > 0. ? smoothstep(-.6, -.2, m.y) * smoothstep(1.6, 1.2, m.y) : 0.; m.y = 1. - abs(1. - abs(m.y));   // past the edge of the picture its own edge is a better guess than bare sky
    vec3 g = in_ < 1. ? envSpec(t, .25) : vec3(0.); if (in_ > 0.) g = mix(g, textureLod(tRefl, clamp(m, vec2(.001), vec2(.999)), 0.).rgb, in_); refl += min(g, vec3(9.)); }
  refl /= float(K);
  float F = .02 + .98 * pow(1. - nv, 5.) / (1. + 14. * lost);
  // what is under it
  float zw = U.mode.y / gl_FragCoord.z, zb = lin(uv), thick = max(zb - zw, 0.) * d / zw; vec2 off = -s * clamp(thick * .35, 0., .30) / max(zw, .5) * vec2(.6, .6); vec2 rim = min(uv, 1. - uv); off *= smoothstep(0., .07, min(rim.x, rim.y)); vec2 u2 = clamp(uv + off, vec2(.001), vec2(.999)); float z2 = lin(u2); if (z2 < zw) { u2 = uv; z2 = zb; } thick = max(z2 - zw, 0.) * d / zw; if (textureLod(tDepth, u2, 0.).r < 1e-6) thick = 60.;
  vec3 bed = textureLod(tScene, u2, 0.).rgb, ext = vec3(.60, .25, .235); vec3 through = exp(-ext * thick); float sh = shadowAt(vW, vec3(0., 1., 0.), gl_FragCoord.xy, true); vec3 L = U.sun.xyz, sun = U.sunCol.rgb * U.sun.w;
  vec3 body = vec3(.012, .050, .046) * (envDiff(vec3(0., 1., 0.)) * .9 + sun * max(L.y, 0.) * .22 * (.25 + .75 * sh)); body += vec3(.01, .06, .045) * sun * sh * clamp(dot(s, -normalize(V.xz + 1e-4)) * 1.2, 0., .5) * .5;   // light through the backs of the waves
  vec3 c = mix(bed * through + body * (1. - through), refl, F);
  // sparkle
  float a = clamp(sqrt(lost * 2. + .00002), .006, .5); vec3 H = normalize(L + V); float nh = max(dot(N, H), 0.), nl = max(dot(N, L), 0.); c += sun * sh * nl * min(D_GGX(nh, a) * V_GGX(nl, nv, a), 60.) * (.02 + .98 * pow(1. - max(dot(V, H), 0.), 5.));
  c = haze(c, vW); float edge = smoothstep(0., .035, max(zb - zw, 0.) * d / zw * max(V.y, .05)); oC = vec4(c * edge, edge);
}
