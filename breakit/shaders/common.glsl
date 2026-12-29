// Shared by every scene shader.
#extension GL_EXT_nonuniform_qualifier : enable
const float PI = 3.14159265;
layout(std140, set = 0, binding = 0) uniform Ubo {
  mat4 vp; mat4 ivp; mat4 sh[3];
  vec4 cam;     // xyz, time
  vec4 sun;     // direction to the sun, intensity
  vec4 res;     // width, height, 1/w, 1/h
  vec4 csm;     // world size of a texel in each cascade, far fade distance
  vec4 mode;    // x: 1 = environment capture, 2 = icon; y: near plane; z: exposure; w: wetness
} U;
struct Inst { vec4 r0, r1, r2, x; };   // x: colour override (bits), material override + 1, flags (1 view model, 2 icon), wear
layout(std430, set = 0, binding = 1) readonly buffer Insts { Inst I[]; };
layout(set = 0, binding = 2) uniform sampler2DArray tAlb;
layout(set = 0, binding = 3) uniform sampler2DArray tNrm;
layout(set = 0, binding = 4) uniform samplerCube tEnv;
layout(set = 0, binding = 5) uniform sampler2DArrayShadow tShadow;
layout(set = 0, binding = 6) uniform sampler2D tAO;
layout(set = 0, binding = 7) uniform sampler2D tScene;
layout(set = 0, binding = 8) uniform sampler2D tDepth;

const int M_GLASS = 0, M_PAPER = 1, M_CERAMIC = 2, M_TERRA = 3, M_SOIL = 4, M_LEAF = 5, M_WOOD = 6, M_LACQUER = 7, M_PLASTIC = 8, M_PAINT = 9, M_STEEL = 10, M_RUBBER = 11, M_BRICK = 12, M_CONCRETE = 13, M_PLASTER = 14,
  M_SHINGLE = 15, M_SIDING = 16, M_FABRIC = 17, M_ALU = 18, M_PCB = 19, M_CRT = 20, M_FLOOR = 21, M_LIGHT = 22, M_ASPHALT = 23, M_GRASS = 24, M_SKIN = 25, M_FOLIAGE = 26, M_BARK = 27, M_CORRUG = 28, M_BLOCK = 29, M_MELON = 30, M_WATER = 31, M_IRON = 32, M_FRUIT = 33;

float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float vnoise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
float vnoise(vec3 p) { float z = floor(p.z), f = p.z - z; f = f * f * (3. - 2. * f); return mix(vnoise(p.xy + z * vec2(37.17, 17.31)), vnoise(p.xy + (z + 1.) * vec2(37.17, 17.31)), f); }
float fbm(vec2 p) { float s = 0., a = .5; for (int i = 0; i < 5; i++) { s += a * vnoise(p); p = p * 2.03 + 17.1; a *= .5; } return s; }
vec3 toLin(vec3 c) { return c * (c * (c * .305306011 + .682171111) + .012522878); }

// Clear late-afternoon sky: Rayleigh and Mie by eye, broken cumulus from noise.
vec3 skyColor(vec3 d, vec3 s, bool disc) {
  float mu = max(dot(d, s), 0.), h = max(d.y, 0.); vec3 zen = vec3(.075, .19, .50), hor = vec3(.50, .66, .88);
  vec3 c = mix(hor, zen, pow(h, .42)) * 1.35; c += vec3(1., .62, .30) * pow(mu, 6.) * .30 * (1. - h); c += vec3(1., .80, .55) * (pow(mu, 60.) * .7 + pow(mu, 500.) * 3.);
  if (disc) c += vec3(1., .9, .75) * smoothstep(.99994, .99998, dot(d, s)) * 900.;
  if (d.y > .015) {
    vec2 p = d.xz / (d.y + .10) * 1.15 + vec2(3.1, 1.7); float n = fbm(p) + .35 * fbm(p * 3.7 + 9.) - .17, cov = smoothstep(.50, .74, n), n2 = fbm(p + s.xz * .16) + .35 * fbm((p + s.xz * .16) * 3.7 + 9.) - .17;
    float lit = clamp(.62 + (n - n2) * 3.2, 0., 1.); vec3 cl = mix(vec3(.50, .56, .66), vec3(1.65, 1.52, 1.34), lit); cl += vec3(1., .85, .6) * pow(mu, 8.) * (1. - cov) * 1.2;
    float hz = smoothstep(.015, .16, d.y); c = mix(c, mix(hor * 1.4, cl, hz), cov * (.30 + .62 * hz)); }
  if (d.y < 0.) c = mix(c, vec3(.20, .20, .19), smoothstep(0., -.08, d.y));
  return c;
}
vec3 envSpec(vec3 r, float rough) { return textureLod(tEnv, r, rough * 4.).rgb; }
vec3 envDiff(vec3 n) { return textureLod(tEnv, n, 5.).rgb; }

float ign(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(.06711056, .00583715)))); }
float shadowAt(vec3 wp, vec3 n, vec2 px, bool cheap) {
  float ndl = clamp(dot(n, U.sun.xyz), 0., 1.);
  for (int c = 0; c < 3; c++) {
    vec3 q = wp + n * (U.csm[c] * (1.5 + 2.5 * (1. - ndl))); vec4 s = U.sh[c] * vec4(q, 1.); vec2 uv = s.xy * .5 + .5; float m = c == 2 ? .003 : .02;
    if (uv.x < m || uv.y < m || uv.x > 1. - m || uv.y > 1. - m || s.z > 1.) continue;
    if (cheap) return texture(tShadow, vec4(uv, float(c), s.z));
    float r = (c == 0 ? 2.2 : 1.6) / 2048., a = ign(px) * 6.2831, sum = 0.; const int K = 12;
    for (int i = 0; i < K; i++) { float t = sqrt((float(i) + .5) / float(K)), b = a + float(i) * 2.39996; sum += texture(tShadow, vec4(uv + vec2(cos(b), sin(b)) * t * r, float(c), s.z)); }
    return sum / float(K);
  }
  return 1.;
}
vec3 tonemap(vec3 c) {   // filmic with a gentle shoulder, desaturating toward white
  c = mat3(.59719, .07600, .02840, .35458, .90834, .13383, .04823, .01566, .83777) * c; vec3 a = c * (c + .0245786) - .000090537, b = c * (.983729 * c + .4329510) + .238081; c = a / b;
  c = mat3(1.60475, -.10208, -.00327, -.53108, 1.10813, -.07276, -.07367, -.00605, 1.07602) * c; return pow(clamp(c, 0., 1.), vec3(1. / 2.2));
}
