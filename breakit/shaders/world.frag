#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "surface.glsl"
layout(location = 0) in vec3 vW; layout(location = 1) in vec3 vN; layout(location = 2) in vec3 vO; layout(location = 3) in vec3 vON; layout(location = 4) flat in uvec4 vD; layout(location = 5) in vec4 vC; layout(location = 6) in float vWear; layout(location = 7) flat in int vI;
layout(location = 0) out vec4 oC;

float D(float nh, float a) { float a2 = a * a, d = nh * nh * (a2 - 1.) + 1.; return a2 / (PI * d * d + 1e-7); }
float Vis(float nl, float nv, float a) { float a2 = a * a; return .5 / (nl * sqrt(nv * nv * (1. - a2) + a2) + nv * sqrt(nl * nl * (1. - a2) + a2) + 1e-5); }
vec2 envBrdf(float r, float nv) { vec4 q = r * vec4(-1., -.0275, -.572, .022) + vec4(1., .0425, 1.04, -.04); float a = min(q.x * q.x, exp2(-9.28 * nv)) * q.x + q.y; return vec2(-1.04, 1.04) * a + q.zw; }

void main() {
  int m = int(vD.x); vec3 V = normalize(U.cam.xyz - vW); vec3 N = normalize(vN), ON = normalize(vON); float cut = 1.;
  Inst t = I[vI]; mat3 M = transpose(mat3(t.r0.xyz, t.r1.xyz, t.r2.xyz)); int fl = int(t.x.z);
  if ((vD.w & 2u) != 0u) {   // leaf cards and chain link: texture-space coordinates travel in the colour
    bool fence = vD.y == 1u; vec4 a = texture(tAlb, vec3(fence ? vO.xy * vec2(2.) + vO.zz * 2. : vC.rg, float(fence ? L_FENCE : L_LEAF))); vec4 nn = texture(tNrm, vec3(vC.rg, float(L_LEAF))); if (fence) { float dist = length(U.cam.xyz - vW); a.a = mix(a.a, .30, smoothstep(10., 26., dist)); }
    if (a.a < .12) discard; float w = max(fwidth(a.a), .02); oC.a = fence ? a.a : clamp((a.a - .42) / w + .5, 0., 1.); if (oC.a < .02) discard;
    vec3 alb = fence ? vec3(.42) : toLin(vec3(.5)) * a.rgb * mix(vec3(1.), vec3(1.3, 1.1, .7), vC.b) * 2.3; if (dot(N, V) < 0. && fence) N = -N; float nl = dot(N, U.sun.xyz); float sh = shadowAt(vW, vec3(0., 1., 0.), gl_FragCoord.xy, true); vec3 L = U.sun.w * vec3(1., .86, .66);
    vec3 dif = fence ? vec3(max(nl, 0.)) : vec3(max(nl, 0.) * .65 + .30) + vec3(.55, .75, .15) * max(-nl, 0.) * .5; vec3 amb = U.mode.x > .5 ? vec3(.35, .45, .60) : envDiff(N); oC.rgb = alb * (dif * L * sh / PI * 1.3 + amb * (fence ? 1. : (.22 + .78 * vC.a))); if (!fence) oC.rgb *= .45 + .55 * vC.a; return; }
  vec3 on; Surf s = surface(m, vO, ON, vW, vD, vC.rgb, vWear, on);
  if ((fl & 8) != 0) {   // frost creeps over it in feathers, thickest at the end, with a glint here and there
    float f = clamp(t.x.w, 0., 1.), n1 = vnoise(vO * 9. + 3.) * .5 + vnoise(vO * 31.) * .3 + vnoise(vO * 97. + 11.) * .2, fe = clamp((vnoise(vO * 23. + 2. * vnoise(vO * 51.)) * .4 + vnoise(vO * 74.) * .35 + vnoise(vO * 210.) * .25 - .22) * 1.8, 0., 1.); float k = smoothstep(0., .30, f * 1.25 - n1 * .85) * (.66 + .34 * smoothstep(.0, .5, fe));
    float gr = vnoise(vO * 420.), gl2 = smoothstep(.80, .95, gr); s.alb = mix(s.alb, mix(vec3(.50, .68, .84), vec3(.86, .93, .98), fe * .6 + gr * .4), k * .88); s.rough = mix(s.rough, mix(.42, .16, gl2), k); s.metal *= 1. - k; s.coat = mix(s.coat, .55 * (1. - fe * .5), k);
    on = normalize(on + (vec3(gr, vnoise(vO.yzx * 420.), vnoise(vO.zxy * 420.)) - .5) * (.45 * k)); s.emit += vec3(.02, .05, .08) * k; }
  N = normalize(M * on); if (dot(N, V) < 0.) N = normalize(N - V * dot(N, V) * 1.02);
  float nv = max(dot(N, V), 1e-3); vec3 R = reflect(-V, N); vec3 f0 = mix(vec3(.04), s.alb, s.metal), dif = s.alb * (1. - s.metal);
  vec3 dx = dFdx(N), dy = dFdy(N); float kv = min(.5 * (dot(dx, dx) + dot(dy, dy)), .18); s.rough = sqrt(clamp(s.rough * s.rough + kv, .0009, 1.)); float a = s.rough * s.rough;
  float ao = s.ao; if (U.mode.x < .5 && (fl & 1) == 0) ao *= texture(tAO, gl_FragCoord.xy * U.res.zw).r;
  vec3 L = U.sun.xyz, H = normalize(L + V); float nl = max(dot(N, L), 0.), nh = max(dot(N, H), 0.), vh = max(dot(V, H), 0.);
  float gl = dot(normalize(vN), L); float sh = nl > 0. && (fl & 2) == 0 ? shadowAt(vW, normalize(vN), gl_FragCoord.xy, (fl & 1) != 0 || U.mode.x > .5) : 1.; if ((vD.w & 1u) == 0u && gl <= 0.) sh = 0.;
  vec3 sun = U.sun.w * vec3(1., .86, .66); vec3 F = f0 + (1. - f0) * pow(1. - vh, 5.); vec3 dl = dif / PI; vec3 c = (dl * (1. - F) + F * D(nh, a) * Vis(nl, nv, a)) * sun * nl * sh;
  if (m == M_SKIN) { float w = clamp((dot(N, L) + .35) / 1.35, 0., 1.); c += dif / PI * sun * sh * max(w - nl, 0.) * vec3(1., .28, .14); }
  if (m == M_LEAF) c += dif / PI * sun * max(-dot(N, L), 0.) * .6;
  bool cap = U.mode.x > .5 && U.mode.x < 1.5; vec3 irr = cap ? mix(vec3(.20, .19, .17), vec3(.42, .55, .80), N.y * .5 + .5) * 1.2 : envDiff(N), spe = cap ? skyColor(R, L, false) * .6 : envSpec(R, s.rough); vec2 eb = envBrdf(s.rough, nv);
  float so = clamp(pow(nv + ao, exp2(-16. * s.rough - 1.)) - 1. + ao, 0., 1.); vec3 aoc = max(vec3(ao), ((ao * (2.0404 * s.alb - .3324) + (-4.7951 * s.alb + .6417)) * ao + (2.7552 * s.alb + .6903)) * ao);
  c += dif * irr * aoc + spe * (f0 * eb.x + eb.y) * so;
  if (s.coat > 0.) { vec3 GN = normalize(vN); if (dot(GN, V) < 0.) GN = -GN; float cn = max(dot(GN, V), 1e-3), fr = (.04 + .96 * pow(1. - cn, 5.)) * s.coat; float cnh = max(dot(GN, H), 0.), cnl = max(dot(GN, L), 0.); c = c * (1. - fr) + envSpec(reflect(-V, GN), .06) * fr * so + D(cnh, .012) * Vis(cnl, cn, .012) * (.04 + .96 * pow(1. - vh, 5.)) * sun * cnl * sh * s.coat; }
  if ((fl & 4) != 0) { float ht = t.x.w * smoothstep(.02, .42, length(vO)) * (.8 + .4 * vnoise(vO.xz * 60. + vO.y * 40.)); s.emit += vec3(4.2, .62, .05) * ht * ht + vec3(3., 1.9, .5) * pow(ht, 6.); }
  c += s.emit;
  float dist = length(U.cam.xyz - vW); if (U.mode.x < 1.5) c = mix(c, vec3(.55, .66, .80) + vec3(.35, .22, .10) * pow(max(dot(-V, L), 0.), 5.), 1. - exp(-dist * .0011));
  oC = vec4(c, 1.);
}
