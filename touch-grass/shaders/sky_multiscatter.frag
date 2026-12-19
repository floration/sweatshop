#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sky_common.glsl"
// Multiple scattering LUT (Hillaire 2020): for a height (v) and sun angle (u), light that has scattered twice,
// gathered from 64 directions over the sphere, with isotropic phase; and f, the fraction of light the air
// around transfers back. All higher orders sum as a geometric series: psi = L2 / (1 - f). Includes light from
// the sunlit ground. Only rerun when the atmosphere's settings change.
void main() {
  float muS = vUV.x * 2.0 - 1.0;
  float r = R_BOT + 0.01 + vUV.y * (R_TOP - R_BOT - 0.02);
  vec3 sunD = vec3(sqrt(max(1.0 - muS * muS, 0.0)), muS, 0.0);
  vec3 L2 = vec3(0.0), fms = vec3(0.0);
  const float ISO = 1.0 / (4.0 * PI);
  const int SQ = 8, N = 20;
  for (int j = 0; j < SQ; j++)
    for (int i = 0; i < SQ; i++) {
      float cy = 1.0 - 2.0 * (float(j) + 0.5) / float(SQ), ph = 2.0 * PI * (float(i) + 0.5) / float(SQ);
      float sy = sqrt(max(1.0 - cy * cy, 0.0));
      vec3 d = vec3(sy * cos(ph), cy, sy * sin(ph));
      float tG = raySphere(r, d.y, R_BOT), tT = raySphere(r, d.y, R_TOP);
      float len = tG > 0.0 ? tG : tT;
      float dt = max(len, 0.0) / float(N);
      vec3 T = vec3(1.0), Ls = vec3(0.0), Fs = vec3(0.0);
      for (int k = 0; k < N; k++) {
        float t = (float(k) + 0.5) * dt;
        vec3 p = vec3(0.0, r, 0.0) + d * t;
        float rp = length(p);
        Medium m = mediumAt(rp);
        vec3 sc = m.scatR + vec3(m.scatM);
        vec3 step = exp(-m.ext * dt);
        vec3 integ = (1.0 - step) / max(m.ext, vec3(1e-7));   // the step's transmittance integrated over its length
        vec3 Ts = sunTransmittance(rp, dot(p / rp, sunD));
        Ls += T * sc * Ts * ISO * integ;
        Fs += T * sc * integ;
        T *= step;
      }
      if (tG > 0.0) {   // the ground: Lambertian, lit by the sun
        vec3 p = vec3(0.0, r, 0.0) + d * tG, n = normalize(p);
        Ls += T * sunTransmittance(R_BOT, dot(n, sunD)) * max(dot(n, sunD), 0.0) * u.sky1.w / PI;
      }
      L2 += Ls; fms += Fs * ISO * 4.0 * PI;
    }
  L2 /= float(SQ * SQ); fms /= float(SQ * SQ);
  vec3 psi = L2 / max(1.0 - fms, vec3(1e-3));
  outC = vec4(psi * ISO * 4.0 * PI, 1.0);   // per unit sun illuminance; used with sigma_s (isotropic, already integrated)
}
