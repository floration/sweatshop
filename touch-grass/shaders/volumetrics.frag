#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 4 volumetrics, step 2 (full res): single scattering in a homogeneous medium (src/env.h) between the
// camera and the surface (or vol_sky_dist of air in front of the sky).
//   transmittance  T = exp(-sigma d)
//   in-scattered   L = (1 - T) * albedo * (sun * phaseHG(cos, g) * shafts + sky * 1/4pi-ish isotropic)
// The sun term carries the shaft occlusion (vol_shafts.frag, sceneVelocity slot) when the sun is on screen.
// inColor = HDR scene, sceneDepth = linear depth.
float phaseHG(float c, float g) { float g2 = g * g; return (1.0 - g2) / (12.566371 * pow(1.0 + g2 - 2.0 * g * c, 1.5)); }
void main() {
  vec3 scene = texture(inColor, vUV).rgb;
  float depth = depthAt(vUV);
  vec3 ray = viewRay(vUV);
  float d = depth > 5e4 ? u.env5.z : length(ray) * depth;
  vec3 dir = normalize(ray);
  float sigma = u.env0.w;
  float T = exp(-sigma * d);
  float shaft = mix(1.0, texture(sceneVelocity, vUV).r, u.env5.y * u.env1.z);
  vec3 sun = u.sunCol.rgb * u.sunDir.w;
  float ph = phaseHG(dot(dir, u.sunDir.xyz), u.env1.w);                // per steradian, normalised over the sphere
  vec3 sky = skyColor(vec3(0.0, 1.0, 0.0)) * 0.6 + skyColor(dir) * 0.4; // sky radiance seen by the air, ~isotropic
  const float ALBEDO = 0.9;                                             // aerosol + water single-scattering albedo
  vec3 ins = (1.0 - T) * ALBEDO * (sun * ph * shaft + sky) * u.env5.x;
  outC = vec4(scene * mix(1.0, T, min(u.env5.x, 1.0)) + ins, 1.0);
}
