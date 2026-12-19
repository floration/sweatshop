#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sky_common.glsl"
#include "clouds_common.glsl"
// IBL step 1 (128x64 equirect, every frame): the environment as the scene sees it: the sky from its LUT, the
// clouds (a cheaper march, 16 steps, no detail), and below the horizon the ground's light (with the clouds'
// shadow). The sun's disc is left out: it's the directional light, not part of the environment.
void main() {
  float az = (vUV.x - 0.5) * 6.2831853, zen = vUV.y * 3.14159265;
  vec3 d = vec3(sin(zen) * sin(az), cos(zen), sin(zen) * cos(az));
  vec3 c = skyColor(d);
  if (d.y > 0.0) {
    float dist;
    vec4 cl = marchClouds(u.camPos.xyz, d, 16, 3, 0.5, true, dist);
    cl = cloudAerial(cl, d, dist);
    c = c * cl.a + cl.rgb;
  } else {
    // the ground: Lambertian, lit by the sun through the clouds and by the sky (sky ambient LUT, its own shadow)
    float sh = cloudShadow(u.camPos.xyz);
    float r0 = R_BOT + max(u.sky2.x, 0.0) + 0.002;
    vec3 sunG = sunTransmittance(r0, u.sunDir.y) * max(u.sunDir.y, 0.0) * u.sunDir.w * sh;
    vec3 g = u.sky1.w / 3.14159265 * sunG + u.sky1.w * skyAmbient(1.0) * mix(0.55, 1.0, sh);
    c = mix(c, g, smoothstep(0.0, 0.06, -d.y));
  }
  outC = vec4(c, 1.0);
}
