#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sky_common.glsl"
#include "clouds_common.glsl"
// Cloud shadow map (256^2, every frame): for the ground point under each texel, the sun's transmittance through
// the cloud layer, exp(-optical depth), 16 steps along the sun's direction across the layer.
void main() {
  vec3 g = vec3(u.cld2.x + (vUV.x - 0.5) * u.cld2.z, 0.0, u.cld2.y + (vUV.y - 0.5) * u.cld2.z);
  vec3 L = u.sunDir.xyz;
  float ly = max(L.y, 0.03);   // a sun on the horizon: the path is long but finite
  float t0 = u.cld0.z / ly, t1 = min(u.cld0.w / ly, t0 + 30000.0);
  const int N = 16;
  float dt = (t1 - t0) / float(N), tau = 0.0;
  for (int i = 0; i < N; i++) tau += cloudDensity(g + L * (t0 + (float(i) + 0.5) * dt), true) * dt;
  outC = vec4(exp(-tau * u.cld0.y), 0.0, 0.0, 1.0);
}
