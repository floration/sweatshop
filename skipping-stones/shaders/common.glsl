// Shared by every scene shader.
const float PI = 3.14159265;
layout(std140, set = 0, binding = 0) uniform Ubo {
  mat4 vp; mat4 ivp; mat4 sh[3];
  vec4 cam;     // xyz, time
  vec4 sun;     // direction to the sun, brightness
  vec4 res;     // width, height, 1/w, 1/h
  vec4 csm;     // world size of a texel in each cascade, -
  vec4 mode;    // x: 1 = mirrored for the lake, 2 = the sky into a cube; y: near plane; z: exposure; w: how cloudy
  vec4 sunCol;  // rgb, haze
  vec4 wind;    // direction it blows to (x, z), how far the gusts have wandered, how strong the waves are
  vec4 wv[24];  // direction x, z, waves per meter x 2 pi, phase
  vec4 wa[6];   // heights
} U;
struct Inst { vec4 r0, r1, r2, x; };   // x: two colors (bits), kind or seed, flags (1 = in the hand, 2 = looked at, 4 = wet)
layout(std430, set = 0, binding = 1) readonly buffer Insts { Inst I[]; };
layout(set = 0, binding = 2) uniform sampler2DArray tAlb;
layout(set = 0, binding = 3) uniform sampler2DArray tNrm;
layout(set = 0, binding = 4) uniform samplerCube tEnv;
layout(set = 0, binding = 5) uniform sampler2DArrayShadow tShadow;
layout(set = 0, binding = 6) uniform sampler2D tAO;
layout(set = 0, binding = 7) uniform sampler2D tScene;
layout(set = 0, binding = 8) uniform sampler2D tDepth;
layout(set = 0, binding = 10) uniform sampler2D tSky;

const int M_GROUND = 0, M_BARK = 1, M_NEEDLE = 2, M_ROCK = 3, M_PLANT = 4, M_STONE = 5, M_TREE = 6, M_PEBBLE = 7, M_WOOD = 8, M_BUCKET = 9, M_BEAST = 10;
const float L_PEBBLE = 0., L_GRAVEL = 1., L_ROCK = 2., L_FOREST = 3., L_MOSS = 4., L_BARK = 5., L_NEEDLE = 6., L_TREE = 7., L_FINE = 8., L_SILT = 9.;

float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float vnoise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
float vnoise(vec3 p) { float z = floor(p.z), f = p.z - z; f = f * f * (3. - 2. * f); return mix(vnoise(p.xy + z * vec2(37.17, 17.31)), vnoise(p.xy + (z + 1.) * vec2(37.17, 17.31)), f); }
float fbm(vec2 p) { float s = 0., a = .5; for (int i = 0; i < 5; i++) { s += a * vnoise(p); p = p * 2.03 + 17.1; a *= .5; } return s; }
vec3 toLin(vec3 c) { return c * (c * (c * .305306011 + .682171111) + .012522878); }

// The sky is UniverseBox's, worked out for this sun; the clouds are ours.
vec3 skyColor(vec3 d, bool disc) {
  vec2 uv = vec2(atan(d.x, -d.z) / (2. * PI) + .5, .5 - asin(clamp(d.y, -1., 1.)) / PI); vec3 c = textureLod(tSky, uv, 0.).rgb; if (!disc) c = min(c, vec3(4.)); vec3 s = U.sun.xyz; float mu = max(dot(d, s), 0.);
  if (d.y > .01 && U.mode.w > .01) {
    vec2 w = U.wind.xy * U.cam.w * .0016, p = d.xz / (d.y + .13) * .85 + vec2(3.1, 1.7) - w; float hi = 1. - U.mode.w * .5;
    float n = fbm(p) + .30 * fbm(p * 4.1 + 9.) - .15, cov = smoothstep(hi - .16, hi + .10, n), n2 = fbm(p + s.xz * .14) + .30 * fbm((p + s.xz * .14) * 4.1 + 9.) - .15;
    float lit = clamp(.60 + (n - n2) * 3.0, 0., 1.); vec3 base = textureLod(tSky, vec2(uv.x, .40), 0.).rgb; vec3 cl = mix(base * .75 + .05, U.sunCol.rgb * (U.sun.w * .20) + base * .55, lit); cl += U.sunCol.rgb * pow(mu, 7.) * (1. - cov) * U.sun.w * .16;
    float wisp = smoothstep(.52, .95, fbm(p * vec2(.35, 1.5) + 31.)) * .30; c = mix(c, base * 1.1 + U.sunCol.rgb * U.sun.w * .06, wisp * (1. - cov)); float hz = smoothstep(.01, .17, d.y); c = mix(c, mix(base * 1.15, cl, hz), cov * (.25 + .68 * hz)); }
  return c;
}
vec3 envSpec(vec3 r, float rough) { return textureLod(tEnv, r, rough * 4.).rgb; }
vec3 envDiff(vec3 n) { return textureLod(tEnv, n, 5.).rgb; }

float ign(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(.06711056, .00583715)))); }
float shadowAt(vec3 wp, vec3 n, vec2 px, bool cheap) {
  float ndl = clamp(dot(n, U.sun.xyz), 0., 1.);
  for (int c = 0; c < 3; c++) {
    vec3 q = wp + n * (U.csm[c] * (1.3 + 2.2 * (1. - ndl))); vec4 s = U.sh[c] * vec4(q, 1.); vec2 uv = s.xy * .5 + .5; float m = c == 2 ? .003 : .015;
    if (uv.x < m || uv.y < m || uv.x > 1. - m || uv.y > 1. - m || s.z > 1.) continue;
    if (cheap) return texture(tShadow, vec4(uv, float(c), s.z));
    float r = (c == 0 ? 2.4 : 1.5) / 2048., a = ign(px) * 6.2831, sum = 0.; const int K = 10;
    for (int i = 0; i < K; i++) { float t = sqrt((float(i) + .5) / float(K)), b = a + float(i) * 2.39996; sum += texture(tShadow, vec4(uv + vec2(cos(b), sin(b)) * t * r, float(c), s.z)); }
    float sh = sum / float(K); if (c == 2) { vec2 e = abs(uv - .5) * 2.; sh = mix(sh, 1., smoothstep(.85, .99, max(e.x, e.y))); } return sh;
  }
  return 1.;
}
// air between here and there: thicker low over the lake
vec3 haze(vec3 c, vec3 P) {
  vec3 v = P - U.cam.xyz; float d = length(v); if (d < 1.) return c; vec3 r = v / d; float low = exp(-max(P.y, 0.) * .022), k = U.sunCol.w * (.00035 + .0011 * low), f = 1. - exp(-d * k); vec3 h = normalize(vec3(r.x, .06, r.z)); vec3 air = envSpec(h, .75) * .92 + U.sunCol.rgb * U.sun.w * .05 * pow(max(dot(r, U.sun.xyz), 0.), 6.); return mix(c, air, f);
}
float D_GGX(float nh, float a) { float a2 = a * a, d = nh * nh * (a2 - 1.) + 1.; return a2 / (PI * d * d + 1e-7); }
float V_GGX(float nl, float nv, float a) { float a2 = a * a; return .5 / (nl * sqrt(nv * nv * (1. - a2) + a2) + nv * sqrt(nl * nl * (1. - a2) + a2) + 1e-5); }
