#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec3 vW; layout(location = 1) in vec3 vN; layout(location = 2) in vec3 vO; layout(location = 3) in vec3 vON; layout(location = 4) flat in uvec4 vD; layout(location = 5) in vec4 vC; layout(location = 6) in vec2 vT; layout(location = 7) flat in int vI;
layout(location = 0) out vec4 oC;

struct S { vec3 alb; float h; vec3 n; float rough, ao, metal, thru; };   // thru: light coming through leaves
S layer(float l, vec2 uv) { vec4 a = texture(tAlb, vec3(uv, l)), b = texture(tNrm, vec3(uv, l)); vec2 q = b.xy * 2. - 1.; return S(a.rgb, a.a, vec3(q, sqrt(max(0., 1. - dot(q, q)))), b.z, b.w, 0., 0.); }
S blend(S a, S b, float w) { float x = a.h + (1. - w), y = b.h + w, m = max(x, y) - .22; float p = max(x - m, 0.), q = max(y - m, 0.); w = q / max(p + q, 1e-4); return S(mix(a.alb, b.alb, w), mix(a.h, b.h, w), mix(a.n, b.n, w), mix(a.rough, b.rough, w), mix(a.ao, b.ao, w), 0., 0.); }
// painted from three sides; n comes out in the space p is in
S tri(float l, vec3 p, vec3 n, float k) {
  vec3 w = pow(abs(n), vec3(5.)); w /= w.x + w.y + w.z; S x = layer(l, p.zy * k), y = layer(l, p.xz * k), z = layer(l, p.xy * k); vec3 g = sign(n + 1e-5);
  vec3 o = normalize(n + vec3(0., x.n.y, x.n.x) * w.x + vec3(y.n.x, 0., y.n.y) * w.y + vec3(z.n.x, z.n.y, 0.) * w.z); return S(x.alb * w.x + y.alb * w.y + z.alb * w.z, x.h * w.x + y.h * w.y + z.h * w.z, o, x.rough * w.x + y.rough * w.y + z.rough * w.z, x.ao * w.x + y.ao * w.y + z.ao * w.z, 0., 0.);
}
vec2 envBrdf(float r, float nv) { vec4 q = r * vec4(-1., -.0275, -.572, .022) + vec4(1., .0425, 1.04, -.04); float a = min(q.x * q.x, exp2(-9.28 * nv)) * q.x + q.y; return vec2(-1.04, 1.04) * a + q.zw; }
float caustic(vec2 p) { float t = U.cam.w * .55, s = 0.; for (int i = 0; i < 2; i++) { vec2 q = p * (1.9 + float(i) * 1.3) + float(i) * 7.; q += .55 * vec2(vnoise(q * .8 + t), vnoise(q * .8 - t + 9.)); float n = vnoise(q + vec2(t, -t * .7)); s += pow(1. - abs(n * 2. - 1.), 7.); } return s; }

S ground(vec3 N, float dist) {
  float beach = vC.r, wood = vC.g, slope = 1. - N.y; vec2 p = vW.xz; float n1 = vnoise(p * .23), n2 = vnoise(p * .045 + 9.), n3 = vnoise(p * 1.1 + 4.); float far = smoothstep(14., 60., dist);
  // only gravel is painted. Whatever is big enough to be called a stone is a real one that can be picked up
  S a = layer(L_PEBBLE, p / .47), b = layer(L_PEBBLE, vec2(p.y, -p.x) / 2.3 + .37); a.alb = mix(a.alb, b.alb, far * .6) * (.80 + .40 * vnoise(p * 2.7 + 3.)); a.n = mix(a.n, b.n, far * .5); S gr = layer(L_GRAVEL, p / .83); S o = blend(a, gr, clamp(smoothstep(.45, .75, n1 * .65 + n3 * .35) + smoothstep(.2, 0., beach) * .2, 0., 1.));
  if (vW.y < -.05) { S si = layer(L_SILT, p / 1.8); o = blend(o, si, smoothstep(-.7, -3.2, vW.y + (n1 - .5) * 1.4)); }
  S f = layer(L_FOREST, p / 1.7), m = layer(L_MOSS, p / 1.35); S lf = layer(L_FOREST, p.yx / 7.3); f.alb = mix(f.alb, lf.alb, .4 * far + .15); f = blend(f, m, clamp(smoothstep(.38, .72, n1 * .5 + n2 * .7) * (1. - slope * 1.5), 0., 1.)); f.alb *= .75 + .5 * n2; o = blend(o, f, clamp(wood * 1.25 - .12 + (n3 - .5) * .35, 0., 1.));
  float rk = smoothstep(.20, .34, slope + (n1 - .5) * .12 + smoothstep(230., 420., vW.y) * .14); if (rk > 0.) { S r = tri(L_ROCK, vW, N, 1. / 3.1), r2 = tri(L_ROCK, vW, N, 1. / 23.); r.alb = mix(r.alb, r2.alb, .45 + .35 * far) * (.75 + .5 * n2); r.ao *= mix(1., r2.ao, .7); vec3 l = (r.n * .5 + r2.n * .9 * (.4 + far)); r.n = vec3(l.x - N.x, l.z - N.z, 1.) ; o = blend(o, r, rk); }
  float sn = smoothstep(300., 390., vW.y + (n2 - .5) * 120. + (vnoise(p * .02) - .5) * 90.) * smoothstep(.55, .36, slope); o.alb = mix(o.alb, vec3(.78, .82, .88), sn); o.rough = mix(o.rough, .75, sn);
  o.n = normalize(vec3(N.x, N.y, N.z) + vec3(o.n.x, 0., o.n.y) * mix(1.25, .8, far)); o.ao *= vC.a; return o;
}
void main() {
  if (U.mode.x == 1. && vW.y < -.03) discard; int m = int(vD.x); vec3 V = U.cam.xyz - vW; float dist = length(V); V /= dist; vec3 N = normalize(vN); Inst t = I[vI]; int fl = int(t.x.w); S s; float alpha = 1.; vec3 GN = N; float wet = 0.;
  if (m == M_GROUND) { s = ground(N, dist); wet = smoothstep(.16, .03, vW.y + (vnoise(vW.xz * .9) - .5) * .10); }
  else if (m == M_NEEDLE || m == M_TREE) {
    float l = m == M_TREE ? L_TREE : L_NEEDLE, mp = textureQueryLod(tAlb, vT).x; s = layer(l, vT); float a = s.h * (1. + mp * .22), w = max(fwidth(a), .02); alpha = clamp((a - .45) / w + .5, 0., 1.); if (alpha < (U.mode.x == 0. ? .02 : .5)) discard; s.alb *= vC.rgb * 2.; s.ao = vC.a; s.n = N; s.rough = .72; s.thru = m == M_TREE ? .35 : .55; }
  else if (m == M_BARK) { s = layer(L_BARK, vT); s.alb *= vC.rgb * 2.; vec3 T = normalize(cross(vec3(0., 1., 0.), N)), B = cross(N, T); s.n = normalize(T * s.n.x + B * s.n.y + N * max(s.n.z, .3)); s.ao *= vC.a; }
  else if (m == M_ROCK) { s = tri(L_ROCK, vW, N, 1. / 1.9); S f = tri(L_FINE, vW, N, 1. / .5); float moss = vD.y == 0u ? 0. : smoothstep(.58, .68, N.y * .50 + vnoise(vW * 1.9) * .34 + vnoise(vW * 9.) * .16); s.alb = s.alb * mix(vec3(1.), vC.rgb / max(dot(vC.rgb, vec3(.333)), .02), .10 * (1. - moss)) * (.8 + .4 * f.h); if (moss > .01) { S q = tri(L_MOSS, vW, N, 1. / .8); s = S(mix(s.alb, q.alb, moss), s.h, normalize(mix(s.n, q.n, moss)), mix(s.rough, .95, moss), mix(s.ao, q.ao, moss), 0., 0.); } s.n = normalize(s.n + f.n * .35); wet = smoothstep(.22, .06, vW.y + (vnoise(vW.xz * 2. + vW.y) - .5) * .12); }
  else if (m == M_WOOD) { s = layer(L_BARK, vec2(vO.x + vO.z, vO.y) * 1.3); s.alb = vC.rgb * (.55 + .7 * s.h); s.n = N; s.rough = .9; wet = smoothstep(.1, .03, vW.y); }
  else if (m == M_PLANT) { s = S(vC.rgb, .5, N, .62, vC.a, 0., .5); }
  else if (m == M_BUCKET) {   // white plastic that has been to the lake before: scuffs, and dirt low down and in the corners
    float n = vnoise(vO * vec3(38., 9., 38.)), sc = smoothstep(.74, .80, vnoise(vec3(vO.x * 60. + vO.y * 190., vO.y * 40., vO.z * 60.))), dirt = smoothstep(.10, .0, vO.y + (n - .5) * .09) * .55 + sc * .14; s = S(mix(vC.rgb * (.92 + .12 * n), toLin(vec3(.46, .42, .35)), dirt), .5, N, .40 + .30 * sc + .25 * dirt, vC.a, 0., 0.); }
  else if (m == M_BEAST) {   // fur, feathers, scales. vT runs along the body and around it, in meters; what is too fine for the picture fades out
    uint pt = vD.y & 15u, sz = vD.y >> 4; float k = float(vD.w) / 255., cell = sz == 1u ? .0055 : sz == 2u ? .026 : .013, fw = max(max(fwidth(vT.x), fwidth(vT.y)), 1e-6); s = S(vC.rgb, .5, N, .82, vC.a, 0., 0.); vec2 q = vT;
    if (pt == 0u) { float f = 5. / cell, on = smoothstep(.9, .25, fw * f), n = vnoise(vec2(q.x * f * .22, q.y * f)), n2 = vnoise(q * .28 / cell); s.alb *= 1. + k * ((n - .5) * .75 * on + (n2 - .5) * .30); s.ao *= mix(1., .72 + .56 * n, k * on); s.rough = .88; }
    else if (pt == 1u || pt == 5u) { float on = smoothstep(.45, .12, fw / cell) * k; vec2 g = (q + (vec2(vnoise(q * .55 / cell), vnoise(q * .55 / cell + 31.)) - .5) * cell * 1.3) / vec2(cell, cell * .8); float row = floor(g.x); g.y += .5 * mod(row, 2.); vec2 f = fract(g) - vec2(0., .5); float r = length(vec2(f.x, f.y * 1.1)), edge = smoothstep(.62, .80, r) * smoothstep(1.02, .85, r), mid = smoothstep(.45, .1, abs(f.y)) * smoothstep(.9, .3, f.x); s.alb *= 1. + on * (.34 * edge - .30 * mid + (hash(vec2(row, floor(g.y))) - .5) * .42); s.ao *= 1. - .12 * on * smoothstep(.12, .0, f.x); s.rough = .66; if (pt == 5u) { float gr = smoothstep(.02, .05, s.alb.g - s.alb.r); float nv = max(dot(N, V), 0.); s.alb = mix(s.alb, mix(vec3(.02, .16, .07), vec3(.05, .05, .20), pow(1. - nv, 1.5)), gr); s.rough = mix(s.rough, .38, gr); } }
    else if (pt == 2u) { float on = smoothstep(.45, .12, fw / .0042); vec2 g = q / .0042; g.y += .5 * mod(floor(g.x), 2.); s.alb *= 1. + .16 * on * (hash(floor(g)) - .5) * 2.; s.rough = .35; s.alb = mix(s.alb, vec3(.92, .94, .92), .75 * k * pow(max(dot(N, normalize(U.sun.xyz * vec3(.6, 1., .6) + V)), 0.), 18.)); }
    else if (pt == 3u) { s.rough = .22 + .3 * k; }
    else if (pt == 7u) { vec2 g = q / vec2(.017, .0125); g.y += .5 * mod(floor(g.x), 2.); vec2 f = abs(fract(g) - .5); float aa = max(fw / .0125, .04); s.alb = mix(s.alb, vec3(.72, .72, .69), smoothstep(aa, -aa, max(f.x, f.y) - .22) * smoothstep(1.2, .5, fw / .0125) + .19 * smoothstep(.5, 1.2, fw / .0125)); s.rough = .5; }   // the checkered back of a loon
    else if (pt == 4u) { float ve = max(smoothstep(.75, .9, abs(sin(vT.x * 2100.))), smoothstep(.8, .95, abs(sin(vT.y * 1100.)))) * smoothstep(.0011, .0003, fw), dk = smoothstep(.3, .1, vC.g); alpha = max(mix(.20, .55, ve), dk); s.alb *= 1. - .6 * ve; s.rough = .18; s.thru = .4; }
    else { float on = smoothstep(.45, .12, fw / cell) * k, w = fract(vT.y / (cell * 1.5)); s.alb *= 1. + on * (.30 * smoothstep(.0, .5, w) - .42 * smoothstep(.12, .0, min(w, 1. - w))); s.rough = .7; s.thru = .16; } }
  else {   // a stone: solid colors in its own space, so bands run right through it
    vec3 c1 = toLin(unpackUnorm4x8(floatBitsToUint(t.x.x)).rgb), c2 = toLin(unpackUnorm4x8(floatBitsToUint(t.x.y)).rgb); vec4 k = unpackUnorm4x8(floatBitsToUint(t.x.z)); float sd = fract(t.x.x * 1e3 + float(vD.y) * .137) * 40.; float size = m == M_STONE ? 1. : 1.3; vec3 q = vO * size;   // k: bands, specks, gloss
    float w = vnoise(q * 60. + sd), w2 = vnoise(q * 190. + sd), bd = sin((q.y * 1.0 + q.x * .35 + (w - .5) * .011) * 1300. / (1. + 2. * k.x)) * .5 + .5; float band = k.x * smoothstep(.45, .8, bd) * (.5 + .7 * w); float sp = smoothstep(.62, .75, w2 * .6 + vnoise(q * 520.) * .4) * k.y;
    vec3 al = mix(c1, c2, clamp(band * .75 + sp * .8, 0., 1.)); if (k.y > .8) al = mix(al, vec3(.55, .30, .24), smoothstep(.55, .72, vnoise(q * 460. + 50.)) * .4); al *= .78 + .44 * w; S f = tri(L_FINE, vO, normalize(vON), 9.); s = S(al * (.75 + .5 * f.h), f.h, vec3(0.), mix(.92, .42, k.z) * (.85 + .3 * f.rough), f.ao, 0., 0.);
    vec3 on = normalize(normalize(vON) + (f.n - normalize(vON)) * .55); s.n = normalize(vec3(dot(t.r0.xyz, on), dot(t.r1.xyz, on), dot(t.r2.xyz, on))); wet = (fl & 4) != 0 ? 1. : m == M_STONE ? smoothstep(.06, .0, vW.y) : smoothstep(.13, .04, vW.y + (vnoise(vW.xz * .9) - .5) * .10); if ((fl & 2) != 0) s.alb = s.alb * 1.7 + .03; }
  N = s.n; if (m == M_NEEDLE || m == M_PLANT || m == M_TREE || m == M_BEAST) { if (dot(N, V) < 0. && m != M_NEEDLE) N = -N; } else if (dot(N, V) < 0.) N = normalize(N - V * dot(N, V) * 1.02);
  s.alb *= mix(1., .55, wet); s.rough = mix(s.rough, .22, wet * .85); float nv = max(dot(N, V), 1e-3), f0 = .04; vec3 dx = dFdx(N), dy = dFdy(N); s.rough = clamp(sqrt(s.rough * s.rough + min(.5 * (dot(dx, dx) + dot(dy, dy)), .2)), .08, 1.); float a = s.rough * s.rough, ao = s.ao; if (U.mode.x == 0. && (fl & 1) == 0) ao *= texture(tAO, gl_FragCoord.xy * U.res.zw).r;
  vec3 L = U.sun.xyz, H = normalize(L + V), sun = U.sunCol.rgb * U.sun.w; float nl = dot(N, L), nh = max(dot(N, H), 0.); float sh = shadowAt(vW, m == M_NEEDLE || m == M_PLANT ? vec3(0., 1., 0.) : normalize(GN), gl_FragCoord.xy, U.mode.x != 0. || (fl & 1) != 0);
  if (vW.y < 0.) { float dp = -vW.y; vec3 at = exp(-vec3(.55, .24, .24) * dp / max(L.y, .45)); sun *= at * (1. - .3 * smoothstep(0., .3, dp)); float ca = caustic(vW.xz + L.xz * dp) * smoothstep(0., .25, dp) * exp(-dp * .45); sun *= .72 + 1.5 * ca; }
  vec3 c = s.alb / PI * sun * sh * (s.thru > 0. ? max(nl * .75 + .25, 0.) + s.thru * pow(max(dot(-V, L), 0.), 3.) * 1.6 : max(nl, 0.)); float so = clamp(pow(nv + ao, exp2(-16. * s.rough - 1.)) - 1. + ao, 0., 1.);
  if (nl > 0. && s.thru <= 0.) c += smoothstep(-.10, .0, vW.y) * sun * sh * nl * D_GGX(nh, a) * V_GGX(nl, nv, a) * (f0 + (1. - f0) * pow(1. - max(dot(V, H), 0.), 5.));
  vec3 amb = envDiff(N); amb = mix(vec3(dot(amb, vec3(.3, .55, .15))) * vec3(1.03, 1., .97), amb, .5); if (vW.y < 0.) amb *= exp(-vec3(.42, .115, .105) * -vW.y * 1.3); amb += toLin(vec3(.34, .33, .28)) * sun * max(L.y, 0.) * .11 * (1. - N.y) * .5;   // off the ground
  vec2 eb = envBrdf(s.rough, s.thru > 0. ? 1. : nv); c += s.alb * amb * ao + envSpec(reflect(-V, N), s.rough) * (f0 * eb.x + eb.y) * so * (vW.y < 0. ? 0. : 1.); if ((fl & 2) != 0) c += s.alb * .12 * pow(1. - nv, 2.);
  oC = vec4(haze(c, vW), alpha);
}
