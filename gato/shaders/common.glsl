// The look of huntergather's style 2C, TOY BOX, in real time: painted wood with the grain showing through, a clear varnish on top, one warm sun, blue sky light.
layout(std430, set = 0, binding = 0) readonly buffer VB { mat4 vp, svNear, svFar, topM; vec4 eye, sun, misc, cr, cu, cf; } V;   // misc: time, near shadow half size, far shadow half size, depth of both
layout(std430, set = 0, binding = 1) readonly buffer BB { vec4 bone[]; };   // the coat from COAT on, then the cat's skin from SKIN on: place and normal of every vertex
layout(set = 0, binding = 2) uniform sampler2DShadow shadowCmp;
layout(set = 0, binding = 3) uniform sampler2D shadowRaw;
layout(set = 0, binding = 4) uniform sampler2D topTex;
layout(set = 0, binding = 5) uniform sampler2D sceneTex;
layout(set = 0, binding = 6) uniform sampler2D aoTex;
layout(set = 0, binding = 7) uniform sampler2D depthTex;
layout(push_constant) uniform PC { vec4 p; vec4 q; };
const int COAT = 0, SKIN = 12;
const vec3 SUNC = vec3(1., .95, .95) * 1.12, SKYC = vec3(.86, .82, 1.) * .78;

uint hh(ivec3 p) { uint h = uint(p.x) * 0x27d4eb2du ^ uint(p.y) * 0x165667b1u ^ uint(p.z) * 0x9E3779B1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; return h ^ (h >> 16); }
float h1(ivec3 p) { return float(hh(p) >> 8) / 16777216.; }
float vn(vec3 p) { ivec3 i = ivec3(floor(p)); vec3 f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(mix(h1(i), h1(i + ivec3(1, 0, 0)), f.x), mix(h1(i + ivec3(0, 1, 0)), h1(i + ivec3(1, 1, 0)), f.x), f.y), mix(mix(h1(i + ivec3(0, 0, 1)), h1(i + ivec3(1, 0, 1)), f.x), mix(h1(i + ivec3(0, 1, 1)), h1(i + ivec3(1, 1, 1)), f.x), f.y), f.z); }
#ifndef VERT
// rings of the wood: bands through a stretched noise, fading to their average where they get finer than a pixel. x: brightness, y: height for the light
vec2 grain(vec3 p, float px) {
    float g = vn(p) * .5 + vn(p * 2.03 + 7.1) * .27 + vn(p * 4.1 + 3.3) * .15 * smoothstep(.5, .12, px) + .04; float x = g * 4.6, w = fwidth(x) * 1.2; float tri = abs(fract(x) * 2. - 1.); float k = smoothstep(.75, .15, w); return vec2(mix(.985, .87 + .23 * tri, k), tri * k);
}
// the sky of the palette: f9caef at the horizon, a29bff, 6061ef overhead; the lawn below
vec3 skyRamp(float y) { return mix(mix(vec3(.947, .591, .863), vec3(.361, .327, 1.), smoothstep(0., .26, y)), vec3(.117, .120, .863), smoothstep(.2, .85, y)); }
vec3 skyAt(vec3 d) { float y = d.y; return y > 0. ? skyRamp(y) : mix(skyRamp(0.) * .75, vec3(.10, .50, .44), smoothstep(0., -.18, y)); }
#endif
float ign(vec2 c) { return fract(52.9829189 * fract(dot(c, vec2(.06711056, .00583715)))); }

#ifndef VERT
float shadowAt(vec3 P, vec3 N) {
    if (dot(P.xz, P.xz) > 8000.) return 1.;
    float nl = clamp(dot(N, V.sun.xyz), 0., 1.); vec4 s = V.svNear * vec4(P + N * .006 * (1.6 - nl), 1); float half_ = V.misc.y, off = 0.; if (any(greaterThan(abs(s.xy), vec2(.94)))) { s = V.svFar * vec4(P + N * .05 * (1.6 - nl), 1); half_ = V.misc.z; off = .5; if (any(greaterThan(abs(s.xy), vec2(.99)))) return 1.; }
    vec2 uv = vec2((s.x * .5 + .5) * .5 + off, s.y * .5 + .5), k = vec2(.25, .5) / half_; float z = s.z, sum = 0., n = 0.; const float RNG = V.misc.w, TAN = .075, WMAX = off > 0. ? .40 : .26;
    // is anything in the way at all, and how far off is it
    for (int i = 0; i < 36; i++) { float r = sqrt((float(i) + .5) / 36.) * WMAX, a = float(i) * 2.39996; float d = textureLod(shadowRaw, uv + vec2(cos(a), sin(a)) * r * k, 0.).r; if (d < z - .0001) { sum += d; n += 1.; } }
    if (n < .5) return 1.; if (n > 35.5) return 0.; float w = clamp((z - sum / n) * RNG * TAN, half_ / 3072. * 2.4, WMAX), lit = 0., an = ign(gl_FragCoord.xy) * 6.2831853 * .16;
    for (int i = 0; i < 32; i++) { float r = sqrt((float(i) + .5) / 32.) * w, a = an + float(i) * 2.39996; vec2 t = uv + vec2(cos(a), sin(a)) * r * k; t.x = off > 0. ? max(t.x, .5005) : min(t.x, .4995); lit += texture(shadowCmp, vec3(t, z - .00004 - w * .0006)); } return smoothstep(0., 1., lit / 32.);
}
// how much sky the big things around leave: looks at a picture of the whole place from above
float openSky(vec3 P, vec3 N) {
    vec3 q = P + N * .10; float o = 0., W = 0.; for (int i = 0; i < 12; i++) { float a = float(i) * 2.39996 + .4, r = .22 + 3.6 * pow(float(i) / 11., 1.5); vec2 d = vec2(cos(a), sin(a)); vec2 u = (V.topM * vec4(q.x + d.x * r, q.y, q.z + d.y * r, 1)).xy * .5 + .5; float h = 30. - textureLod(topTex, u, 0.).r * 40., w = 1. / (.6 + r * .35) * (1. + dot(d, N.xz) * .7); o += w * clamp((h - q.y) / (r * 1.1 + .25), 0., 1.); W += w; } return 1. - .62 * o / W;
}
float D(float nh, float a) { float a2 = a * a, d = nh * nh * (a2 - 1.) + 1.; return a2 / (3.14159 * d * d); }
// one painted, varnished surface. coat: how much varnish
vec3 shade(vec3 P, vec3 N, vec3 alb, float rough, float coat, float ao) {
    vec3 E = normalize(V.eye.xyz - P), L = V.sun.xyz, H = normalize(E + L); if (dot(N, E) < 0.) N = normalize(N - E * dot(N, E) * 1.02); float nl = max(dot(N, L), 0.), nv = max(dot(N, E), .02), nh = max(dot(N, H), 0.), vh = max(dot(E, H), 0.); float sh = nl > 0. ? shadowAt(P, N) : 0.;
    vec3 am = mix(vec3(.60, .47, .68), SKYC, smoothstep(-1., .8, N.y)) * ao; vec3 c = alb * (SUNC * nl * sh + am + alb * .10 * ao);
    float f = .04 + .96 * pow(1. - vh, 5.); c += SUNC * nl * sh * D(nh, rough * rough) * f * .22;
    // the varnish: the sky, and the sun as a soft round lamp
    vec3 R = reflect(-E, N); float fr = .035 + .60 * pow(1. - nv, 5.), rl = dot(R, L); c += (skyAt(R) * mix(.35, 1., sh * .5 + .5) * ao * ao + vec3(1., .97, .98) * 9. * smoothstep(.955, .992, rl) * sh) * fr * coat; return c;
}
#endif
vec3 haze(vec3 c, vec3 P) { float d = length(P - V.eye.xyz); return mix(c, vec3(.62, .50, .95), .55 * smoothstep(35., 240., d)); }
vec3 lin(vec3 c) { return mix(c / 12.92, pow((c + .055) / 1.055, vec3(2.4)), step(.04045, c)); }
vec3 enc(vec3 c) { c = clamp(c, 0., 1.); return mix(c * 12.92, 1.055 * pow(c, vec3(1. / 2.4)) - .055, step(.0031308, c)); }
float smin2(float a, float b, float k) { float h = max(k - abs(a - b), 0.) / k; return min(a, b) - h * h * k * .25; }
float sdRoad(vec2 p) { return smin2(length(p) - 10., max(abs(p.x) - 3.6, p.y), 5.); }   // the same formula sits in town.h
