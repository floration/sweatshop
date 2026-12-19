#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sky_common.glsl"
// Sky light for the scene (2x1, every frame, per unit sun illuminance), from the sky-view LUT:
//   x = 1: a surface facing up: the sky's cosine-weighted average radiance (irradiance / pi), so a Lambert
//          surface of albedo a reflects a * this
//   x = 0: a surface facing down sees the ground: albedo / pi * (sun on the ground + sky on the ground)
// indirectLight() blends the two by the normal.
void main() {
  vec3 up = vec3(0.0); float w = 0.0;
  for (int j = 0; j < 8; j++)
    for (int i = 0; i < 16; i++) {
      float el = (float(j) + 0.5) / 8.0 * (PI * 0.5), az = (float(i) + 0.5) / 16.0 * PI;
      float tv = sqrt(el / (PI * 0.5));
      float wt = sin(el) * cos(el);   // cos(zenith) * solid angle
      up += texture(skyViewLUT, vec2(az / PI, 0.5 + 0.5 * tv)).rgb * wt;
      w += wt;
    }
  up /= w;
  float r0 = R_BOT + max(u.sky2.x, 0.0) + 0.002;
  vec3 sunG = sunTransmittance(r0, u.sunDir.y) * max(u.sunDir.y, 0.0);
  vec3 down = u.sky1.w / PI * (sunG + PI * up);
  outC = vec4(gl_FragCoord.x < 1.0 ? down : up, 1.0);
}
