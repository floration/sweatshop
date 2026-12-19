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
  vec3 d = normalize(sceneRay(vNdc));
  vec3 c = skyColor(d);
  float s = dot(d, u.sunDir.xyz);
  if (u.sky0.x > 0.5) {
    if (u.sky2.z > 0.5) {
      const float RAD = 0.004654;                       // the sun's angular radius, rad
      float ang = acos(clamp(s, -1.0, 1.0));
      float px = scenePixelAngle();                     // a pixel's angle near the centre
      float cov = clamp((RAD - ang) / max(px, 1e-6) + 0.5, 0.0, 1.0);
      if (cov > 0.0) {
        float mu = sqrt(max(1.0 - (ang / RAD) * (ang / RAD), 0.0));
        float ul = 0.6 * u.sky6.x;                       // limb darkening coefficient (0.6 = the real sun in the visible)
        float limb = (1.0 - ul * (1.0 - mu)) / (1.0 - ul / 3.0);   // linear law, mean 1 over the disc
        vec3 L = u.sky3.rgb * u.sunDir.w / (3.14159265 * RAD * RAD) * limb;
        float m = max(L.r, max(L.g, L.b));
        if (m > u.sky3.w) L *= u.sky3.w / m;
        c += L * cov * (1.0 - 0.97 * skyRain());
      }
    }
    if (u.sky6.y > 0.0 && d.y > 0.0) {   // stars: one per cell of a fine grid on the sky, only seen once the sky is dark
      vec3 p = d * 260.0, cell = floor(p);
      uint seed = pcg(uint(int(cell.x) + 4096) * 73856093u ^ uint(int(cell.y) + 4096) * 19349663u ^ uint(int(cell.z) + 4096) * 83492791u);
      float h = float(seed) * (1.0 / 4294967296.0);
      if (h > 0.985) {
        vec3 sp = normalize(cell + 0.5 + (vec3(h01(seed + 1u), h01(seed + 2u), h01(seed + 3u)) - 0.5) * 0.7);
        float a = acos(clamp(dot(d, sp), -1.0, 1.0)) / max(scenePixelAngle(), 1e-6);
        float mag = pow((h - 0.985) / 0.015, 6.0);           // a few bright, many faint
        float tw = 1.0 + u.sky6.z * 0.5 * sin(u.camPos.w * (7.0 + 9.0 * h01(seed + 4u)) + h * 60.0) * (1.0 - d.y);
        vec3 tint = mix(vec3(1.0, 0.8, 0.62), vec3(0.75, 0.85, 1.0), h01(seed + 5u));
        c += tint * u.sky6.y * 4e-3 * mag * tw * exp(-a * a * 1.4) * smoothstep(0.0, 0.12, d.y) * (1.0 - skyRain());
      }
    }
  } else {
    c += u.sunCol.rgb * u.sunDir.w * smoothstep(0.99965, 0.9998, s) * 40.0;
  }
  outC = vec4(c, 1.0);
  // the sky is infinitely far away: only camera rotation moves it
  outVel = motionVector(u.viewProj * vec4(d, 0.0), u.prevViewProj * vec4(d, 0.0));
}
