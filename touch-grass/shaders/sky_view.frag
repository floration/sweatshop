#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sky_common.glsl"
// Sky-view LUT (192x108), every frame: the sky's radiance from the camera's height for each direction, per unit
// of sun illuminance. Columns: azimuth from the sun, 0..180 degrees (the sky is symmetric about the sun's plane).
// Rows: elevation, packed around the horizon (skyViewUV in common.glsl). Single scattering (Rayleigh + Mie with
// their phase functions, the planet's shadow through the transmittance LUT) plus multiple scattering from the
// LUT in inColor. 30 samples, spaced quadratically (dense near the camera, where the air is thick).
#define msLUT inColor
vec3 msAt(float r, float muS) {
  return texture(msLUT, vec2(muS * 0.5 + 0.5, clamp((r - R_BOT) / (R_TOP - R_BOT), 0.0, 1.0))).rgb;
}
void main() {
  float tv = vUV.y * 2.0 - 1.0;
  float el = sign(tv) * tv * tv * (PI * 0.5), az = vUV.x * PI;
  vec3 d = vec3(cos(el) * cos(az), sin(el), cos(el) * sin(az));
  float sEl = asin(clamp(u.sunDir.y, -1.0, 1.0));
  vec3 sunD = vec3(cos(sEl), sin(sEl), 0.0);
  float r0 = R_BOT + max(u.sky2.x, 0.0) + 0.002;
  float tG = raySphere(r0, d.y, R_BOT), tT = raySphere(r0, d.y, R_TOP);
  float len = tG > 0.0 ? tG : tT;
  float c = dot(d, sunD), pR = phaseRayleigh(c), pM = phaseMie(c, u.sky0.z);
  const int N = 30;
  vec3 L = vec3(0.0), T = vec3(1.0);
  for (int i = 0; i < N; i++) {
    float a = float(i) / float(N), b = float(i + 1) / float(N);
    float t0 = len * a * a, t1 = len * b * b, dt = t1 - t0, t = 0.5 * (t0 + t1);
    vec3 p = vec3(0.0, r0, 0.0) + d * t;
    float rp = length(p);
    vec3 up = p / rp;
    float muS = dot(up, sunD);
    Medium m = mediumAt(rp);
    vec3 S = sunTransmittance(rp, muS) * (m.scatR * pR + m.scatM * pM) + msAt(rp, muS) * (m.scatR + vec3(m.scatM)) * u.sky2.y;
    vec3 step = exp(-m.ext * dt);
    L += T * S * (1.0 - step) / max(m.ext, vec3(1e-7));   // analytic integral over the step
    T *= step;
  }
  outC = vec4(L, 1.0);
}
