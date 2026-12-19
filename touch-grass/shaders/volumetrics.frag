#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sky_common.glsl"
// Stage 4 composite (full res): what lies between the camera and each pixel. inColor = HDR scene,
// sceneDepth = linear depth, sceneVelocity = light shafts (vol_shafts.frag), sceneHDR = the clouds (cloud_resolve).
//   clouds             on sky pixels: sky * transmittance + cloud light (everything in the scene is nearer)
//   aerial perspective the atmosphere itself (Rayleigh + Mie at the camera's height, the same coefficients as the
//                      sky) between the camera and a surface. Sky pixels already have it, in their LUT.
//   ground fog         exponential height fog (fog per metre at the ground, fog_height scale height), its optical
//                      depth along the ray integrated exactly; forward-scattering phase (fog_phase_g)
//   weather haze       env.h: humidity-swollen aerosols, rain and dust (Henyey-Greenstein g = 0.75)
// All lit by the sun through the atmosphere (sunCol), through the clouds at the camera (cloud shadow map) and the
// screen-space shafts, plus the sky's own light (IBL irradiance, ~isotropic). The media are mixed along the ray:
// one transmittance exp(-sum of optical depths) and an optical-depth-weighted source (single scattering in a
// homogeneous mixture).
// With the volumetric fog march on (vol_light.frag, in the sceneVelocity slot instead of the shafts): the near
// air comes from the march (shadowed, uneven fog) and the ground fog + haze here only cover what's beyond it.
float phaseHG(float c, float g) { float g2 = g * g; return (1.0 - g2) / (12.566371 * pow(max(1.0 + g2 - 2.0 * g * c, 1e-4), 1.5)); }
// the march's result, upsampled: taps weighted by how well their depth matches this pixel's
vec4 nearVolume(float depth) {
  vec2 ts = 1.0 / vec2(textureSize(sceneVelocity, 0));
  vec4 acc = vec4(0.0); float ws = 0.0;
  for (int i = 0; i < 4; i++) {
    vec2 o = (vec2(i & 1, i >> 1) - 0.5) * ts;
    float dz = abs(depthAt(vUV + o) - depth) / max(depth, 0.1);
    float w = exp(-dz * 20.0) + 1e-3;
    acc += texture(sceneVelocity, vUV + o) * w; ws += w;
  }
  return acc / ws;
}
void main() {
  vec3 scene = texture(inColor, vUV).rgb;
  float depth = depthAt(vUV);
  vec3 ray = viewRay(vUV), dir = normalize(ray);
  bool sky = depth > 5e4;
  float d = sky ? u.env5.z : length(ray) * depth;
  bool march = u.vol0.x > 0.5;
  float t0 = march ? min(sky ? 1e9 : d, u.vol0.z) : 0.0;   // where the analytic fog and haze start
  float shaft = march ? 1.0 : mix(1.0, texture(sceneVelocity, vUV).r, u.env5.y * u.env1.z);
  int cdbg = int(u.cld4.w + 0.5);
  if (u.cld1.w > 0.5) {
    vec4 cl = texture(sceneHDR, vUV);
    if (sky) scene = cdbg == 1 ? cl.rgb : scene * cl.a + cl.rgb;
    else if (cdbg == 1) scene = vec3(0.0);
  }
  if (cdbg == 2 && !sky) { outC = vec4(vec3(cloudShadow(u.camPos.xyz + ray * depth)) * 0.5 / max(u.post0.x, 1e-6), 1.0); return; }
  float c = dot(dir, u.sunDir.xyz);
  if (u.sky0.x < 0.5) {   // the gradient sky: the weather haze only (its fog is in the scene shaders)
    float sigma = u.env0.w, T = exp(-sigma * d);
    vec3 sun = u.sunCol.rgb * u.sunDir.w;
    vec3 skyL = skyColor(vec3(0.0, 1.0, 0.0)) * 0.6 + skyColor(dir) * 0.4;
    vec3 ins = (1.0 - T) * 0.9 * (sun * phaseHG(c, u.env1.w) * shaft + skyL) * u.env5.x;
    vec3 res = scene * mix(1.0, T, min(u.env5.x, 1.0)) + ins;
    if (march) { vec4 nv = nearVolume(depth); res = res * nv.a + nv.rgb; }
    outC = vec4(res, 1.0);
    return;
  }
  vec3 sunE = u.sunCol.rgb * u.sunDir.w * cloudShadow(u.camPos.xyz) * shaft;
  vec3 amb = u.cld5.y > 0.5 ? (iblDiffuse(vec3(0.0, 1.0, 0.0)) * 0.7 + iblDiffuse(vec3(0.0, -1.0, 0.0)) * 0.3)
                            : skyAmbient(1.0) * 0.7 + skyAmbient(-1.0) * 0.3;
  vec3 od = vec3(0.0), odJ = vec3(0.0);
  if (!sky) {   // the atmosphere (its coefficients are per km)
    Medium m = mediumAt(R_BOT + max(u.sky2.x, 0.0) + max(u.camPos.y, 0.0) / 1000.0);
    vec3 o = m.ext * d / 1000.0, ie = 1.0 / max(m.ext, vec3(1e-9));
    vec3 J = (m.scatR * phaseRayleigh(c) + m.scatM * phaseMie(c, u.sky0.z)) * ie * sunE + (m.scatR + m.scatM) * ie * amb;
    od += o; odJ += o * J;
  }
  if (u.cld3.x > 0.0) {   // ground fog, from t0 on
    float H = u.cld3.y, k = dir.y / H, y0 = u.camPos.y;
    float dist = sky ? u.env5.z * 4.0 : d;
    float a = min(t0, dist);
    float o = abs(k * dist) < 1e-4 ? u.cld3.x * exp(-y0 / H) * (dist - a) : u.cld3.x * exp(-y0 / H) * (exp(-k * a) - exp(-k * dist)) / k;
    vec3 J = 0.95 * (sunE * phaseHG(c, u.cld3.z) + amb);
    od += vec3(o); odJ += o * J;
  }
  {   // weather haze, from t0 on
    float o = u.env0.w * max(d - t0, 0.0);
    vec3 J = 0.9 * (sunE * phaseHG(c, u.env1.w) + amb);
    od += vec3(o); odJ += o * J;
  }
  od *= u.env5.x; odJ *= u.env5.x;
  vec3 T = exp(-od);
  vec3 ins = odJ / max(od, vec3(1e-9)) * (1.0 - T);
  vec3 res = scene * T + ins;
  if (march) { vec4 nv = nearVolume(depth); res = res * nv.a + nv.rgb; }
  outC = vec4(res, 1.0);
}
