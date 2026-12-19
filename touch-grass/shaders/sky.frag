#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Stage 4 for pixels that hit nothing: the sky itself and the sun's disc.
// Physical sky: the disc is the sun's radiance (illuminance / its solid angle, 0.533 deg across) through the
// atmosphere, with limb darkening, antialiased over a pixel, capped by sky_sun_clamp so it stays inside the
// RGBA16F range (and the glare from it in proportion).
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 outC;
layout(location = 1) out vec2 outVel;
void main() {
  vec3 d = normalize(u.camFwd.xyz + u.camRight.xyz * (vNdc.x * u.camRight.w) - u.camUp.xyz * (vNdc.y * u.camUp.w));
  vec3 c = skyColor(d);
  float s = dot(d, u.sunDir.xyz);
  if (u.sky0.x > 0.5) {
    if (u.sky2.z > 0.5) {
      const float RAD = 0.004654;                       // the sun's angular radius, rad
      float ang = acos(clamp(s, -1.0, 1.0));
      float px = 2.0 * u.camUp.w / u.fogP.z;            // a pixel's angle near the centre
      float cov = clamp((RAD - ang) / max(px, 1e-6) + 0.5, 0.0, 1.0);
      if (cov > 0.0) {
        float mu = sqrt(max(1.0 - (ang / RAD) * (ang / RAD), 0.0));
        float limb = (1.0 - 0.6 * (1.0 - mu)) / 0.8;    // linear limb darkening, mean 1 over the disc
        vec3 L = u.sky3.rgb * u.sunDir.w / (3.14159265 * RAD * RAD) * limb;
        float m = max(L.r, max(L.g, L.b));
        if (m > u.sky3.w) L *= u.sky3.w / m;
        c += L * cov * (1.0 - 0.97 * skyRain());
      }
    }
  } else {
    c += u.sunCol.rgb * u.sunDir.w * smoothstep(0.99965, 0.9998, s) * 40.0;
  }
  outC = vec4(c, 1.0);
  // the sky is infinitely far away: only camera rotation moves it
  outVel = motionVector(u.viewProj * vec4(d, 0.0), u.prevViewProj * vec4(d, 0.0));
}
