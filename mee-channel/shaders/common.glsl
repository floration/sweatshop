struct Inst { vec4 r0, r1, r2; vec4 a, b; };   // rows of a 3x4 matrix.  a: species, seed, painted ring, sway   b: diameter, height, hollow direction, hollow size
layout(std430, set = 0, binding = 0) readonly buffer SceneB { mat4 vp, ivp, sh[2]; vec4 cam, sunD, sunC, skyC, gndC, fogC, wind, misc; } S;
layout(std430, set = 0, binding = 1) readonly buffer InstB { Inst I[]; };
layout(set = 0, binding = 2) uniform sampler2D fontT;
layout(set = 0, binding = 3) uniform sampler2D atlas;
layout(set = 0, binding = 4) uniform sampler2DShadow shadowT;
layout(push_constant) uniform PC { vec4 a, b; } pc;

float hash1(vec3 p) { p = fract(p * vec3(0.1031, 0.1130, 0.1370)); p += dot(p, p.yzx + 33.33); return fract((p.x + p.y) * p.z); }
float noise(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3 - 2 * f);
    return mix(mix(mix(hash1(i), hash1(i + vec3(1, 0, 0)), f.x), mix(hash1(i + vec3(0, 1, 0)), hash1(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(hash1(i + vec3(0, 0, 1)), hash1(i + vec3(1, 0, 1)), f.x), mix(hash1(i + vec3(0, 1, 1)), hash1(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
float fbm(vec3 p) { return 0.53 * noise(p) + 0.27 * noise(p * 2.03 + 7.1) + 0.14 * noise(p * 4.1 + 3.7) + 0.06 * noise(p * 8.3); }
float ign(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }

vec3 instPos(Inst q, vec3 p) { vec4 h = vec4(p, 1); return vec3(dot(q.r0, h), dot(q.r1, h), dot(q.r2, h)); }
vec3 instNrm(Inst q, vec3 n) { vec3 s = vec3(dot(vec3(q.r0.x, q.r1.x, q.r2.x), vec3(q.r0.x, q.r1.x, q.r2.x)), dot(vec3(q.r0.y, q.r1.y, q.r2.y), vec3(q.r0.y, q.r1.y, q.r2.y)), dot(vec3(q.r0.z, q.r1.z, q.r2.z), vec3(q.r0.z, q.r1.z, q.r2.z))); n /= max(s, vec3(1e-8)); return normalize(vec3(dot(q.r0.xyz, n), dot(q.r1.xyz, n), dot(q.r2.xyz, n))); }
// the whole tree leans with the wind, more toward the top
vec3 sway(Inst q, vec3 wp, float y) { float f = clamp(y, 0, 1), ph = q.a.y * 1.7 + (q.r0.w + q.r2.w) * 0.07; float w = 0.45 + 0.55 * sin(S.cam.w * (0.55 + 0.1 * fract(q.a.y * 0.37)) + ph) ; wp.xz += S.wind.xy * (q.a.w * S.wind.z * f * f * w); return wp; }

float shadowOne(int c, vec3 p, float bias) {
    vec4 h = S.sh[c] * vec4(p, 1); vec2 uv = h.xy * 0.5 + 0.5; if (any(lessThan(uv, vec2(0.004))) || any(greaterThan(uv, vec2(0.996))) || h.z > 1) return -1;
    float s = 0; vec2 px = vec2(0.5, 1.0) / S.misc.z, b = vec2((uv.x + c) * 0.5, uv.y); for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) s += texture(shadowT, vec3(b + vec2(x, y) * px * 1.2, h.z - bias)); return s / 9;
}
float shadowAt(vec3 p, vec3 n) { n *= max(1.0, 2048.0 / S.misc.z); /* misc.z: side of a shadow map. Coarser ones need more room */ float s = shadowOne(0, p + n * 0.015, 0.00004); if (s < 0) { s = shadowOne(1, p + n * 0.12, 0.0005); if (s < 0) s = 0.55; } return s; }
vec3 ambient(vec3 n) { return mix(S.gndC.rgb, S.skyC.rgb, n.y * 0.5 + 0.5); }
