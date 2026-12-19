#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 4, volumetric fog and light (at vol_res): the near air (out to vol_dist, or the surface) ray marched with
// vol_steps samples. At each: the ground fog's density (fog x exp(-height / fog_height)), made uneven by a drifting
// 3D noise (fog_noise), plus the weather haze; the sun through the shadow map and the clouds (so pills, the glass
// and gaps in the clouds throw real shafts into the fog), forward scattered (Henyey-Greenstein); the sky's light.
// Energy-conserving integration per step (Hillaire 2015): in-scatter x (1 - exp(-sigma dt)) / sigma.
// Out: rgb in-scattered light, a transmittance; volumetrics.frag composites it and does the air beyond analytically.
// A per-pixel dither offsets the samples (fixed on screen, so it doesn't crawl), smoothed by the upsample.
float phaseHG(float c, float g) { float g2 = g * g; return (1.0 - g2) / (12.566371 * pow(max(1.0 + g2 - 2.0 * g * c, 1e-4), 1.5)); }
float ignV(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }
float sunVis(vec3 Q) {
  if (u.shd0.x < 0.5) return 1.0;
  vec4 c = u.shadowVP * vec4(Q, 1.0);
  if (max(abs(c.x), abs(c.y)) >= 1.0) return 1.0;
  return texture(sunShadowCmp, vec3(c.xy * 0.5 + 0.5, c.z + 0.02 / (2.0 * u.shd1.z)));
}
float fogDensity(vec3 Q) {
  float d = u.cld3.x * exp(-max(Q.y, 0.0) / u.cld3.y);
  if (u.vol0.w > 0.0) {
    vec3 drift = vec3(u.w0.x, 0.15, u.w0.y) * u.vol1.y * u.camPos.w;
    float n = texture(cloudNoise, (Q - drift) / u.vol1.x).r * 0.65 + texture(cloudNoise, (Q - drift * 1.7) / (u.vol1.x * 0.37)).g * 0.35;
    d *= max(1.0 + u.vol0.w * (n * 2.0 - 1.0) * 1.6, 0.0);
  }
  return d;
}
void main() {
  float depth = depthAt(vUV);
  vec3 ray = viewRay(vUV);
  float rl = length(ray);
  vec3 dir = ray / rl;
  float tEnd = min(depth > 5e4 ? 1e9 : depth * rl, u.vol0.z);
  int n = int(u.vol0.y);
  float dt = tEnd / float(n), j = ignV(gl_FragCoord.xy);
  float c = dot(dir, u.sunDir.xyz);
  float phF = phaseHG(c, u.cld3.z), phH = phaseHG(c, u.env1.w);
  vec3 sunE = u.sunCol.rgb * u.sunDir.w;
  vec3 amb = u.cld5.y > 0.5 ? (iblDiffuse(vec3(0.0, 1.0, 0.0)) * 0.7 + iblDiffuse(vec3(0.0, -1.0, 0.0)) * 0.3)
                            : skyAmbient(1.0) * 0.7 + skyAmbient(-1.0) * 0.3;
  vec3 ins = vec3(0.0);
  float T = 1.0;
  for (int i = 0; i < 128; i++) {
    if (i >= n) break;
    vec3 Q = u.camPos.xyz + dir * ((float(i) + j) * dt);
    float fog = fogDensity(Q) * u.env5.x, haze = u.env0.w * u.env5.x;
    float sig = fog + haze;
    if (sig <= 1e-7) continue;
    vec3 S = 0.95 * (sunE * sunVis(Q) * cloudShadow(Q) * (fog * phF + haze * phH) + amb * sig);
    float e = exp(-sig * dt);
    ins += T * S * (1.0 - e) / sig;
    T *= e;
  }
  outC = vec4(ins, T);
}
