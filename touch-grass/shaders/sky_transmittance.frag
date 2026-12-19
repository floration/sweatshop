#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sky_common.glsl"
// Transmittance LUT: exp(-optical depth) from (r, mu) to the top of the atmosphere. Only rerun when the
// atmosphere's settings change.
void main() {
  float r, mu;
  transFromUV(vUV, r, mu);
  float len = raySphere(r, mu, R_TOP);
  const int N = 40;
  vec3 od = vec3(0.0);
  float dt = max(len, 0.0) / float(N);
  for (int i = 0; i < N; i++) {
    float t = (float(i) + 0.5) * dt;
    float ri = sqrt(r * r + t * t + 2.0 * r * mu * t);
    od += mediumAt(ri).ext * dt;
  }
  outC = vec4(exp(-od), 1.0);
}
