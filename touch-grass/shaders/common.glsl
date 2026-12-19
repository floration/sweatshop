// Shared by every shader: the per-frame uniforms, hashing/noise, sky, fog and tonemapping.
layout(set = 0, binding = 0) uniform U {
  mat4 viewProj;
  vec4 camPos;    // xyz, time (s)
  vec4 camRight;  // xyz, tan(half fov x)
  vec4 camUp;     // xyz, tan(half fov y)
  vec4 camFwd;    // xyz, exposure
  vec4 sunDir;    // xyz toward the sun, intensity
  vec4 sunCol;    // rgb, ambient
  vec4 fogP;      // density, screen w, screen h, player count
  vec4 gA;        // length, length variance, width, density
  vec4 gB;        // lod distance, lod min, far width boost, lean
  vec4 gC;        // mow, tint variance, patch, ao
  vec4 gD;        // translucency, spec, normal strength, roughness scale
  vec4 gE;        // blade select (-1 mix), brightness, tile size, field half size
  vec4 w0;        // wind dir x, wind dir z, strength, speed
  vec4 w1;        // wavelength, gust, gust scale, flutter
  vec4 tr;        // trample radius, trample strength, saturation, 0
  vec4 players[8];// feet xyz, radius (0 = none)
} u;

uint pcg(uint v) {
  uint s = v * 747796405u + 2891336453u;
  uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u;
  return (w >> 22u) ^ w;
}
float h01(uint v) { return float(pcg(v)) * (1.0 / 4294967296.0); }

float hash2(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  float a = hash2(i), b = hash2(i + vec2(1, 0)), c = hash2(i + vec2(0, 1)), d = hash2(i + vec2(1, 1));
  return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
float fbm(vec2 p) { return vnoise(p) * 0.55 + vnoise(p * 2.07 + 13.1) * 0.3 + vnoise(p * 4.13 + 7.7) * 0.15; }

const vec3 ZENITH = vec3(0.16, 0.34, 0.78);
const vec3 HORIZON = vec3(0.62, 0.74, 0.86);
const vec3 BELOW = vec3(0.30, 0.34, 0.30);

vec3 skyColor(vec3 d) {
  float y = d.y;
  vec3 c = y >= 0.0 ? mix(HORIZON, ZENITH, pow(clamp(y, 0.0, 1.0), 0.55)) : mix(HORIZON, BELOW, pow(clamp(-y, 0.0, 1.0), 0.45));
  float s = max(dot(d, u.sunDir.xyz), 0.0);
  c += u.sunCol.rgb * (pow(s, 12.0) * 0.18 + pow(s, 200.0) * 0.6);
  return c * (0.35 + 0.65 * clamp(u.sunDir.w / 3.0, 0.0, 2.0));
}

vec3 applyFog(vec3 c, vec3 wp) {
  vec3 d = wp - u.camPos.xyz;
  float dist = length(d);
  float f = 1.0 - exp(-dist * u.fogP.x);
  return mix(c, skyColor(d / max(dist, 1e-4)), f);
}

vec3 tonemap(vec3 c) {
  c *= u.camFwd.w;
  return clamp((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0);   // ACES fit
}
