#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// End of the optics, just before the sensor: the light the lens forms on the sensor, scattered by everything in the
// way (src/env.h, src/process.h). One pass, one shared blur pyramid (bloom_*.frag):
//   inColor = the image (after depth of field and the shutter), sceneDepth slot = lens surface map,
//   sceneVelocity slot = image at 1/4 res (near blur), sceneHDR slot = the summed bloom pyramid (the long-tailed
//   point spread function, divided by the level count here)
// In the order the light meets them:
//   front element (if stage 7 runs): it's far out of focus, so everything on it is seen soft (defocus grows as the
//     aperture opens). Water drops are little lenses: the image behind is displaced along the drop's slope and seen
//     out of focus through thick ones. Smudges, fog, film and dust scatter part of the light into a wide halo
//     (veiling glare): mix(image, wide, s), energy conserving, visible only around bright light. Dust specks block a
//     little and glow when backlit.
//   bloom: glass, coatings and the sensor stack spread every point a little: mix(image, psf, bloom_strength)
//   halation: light that went through the sensor stack and bounced back from behind as a red halo, from highlights
//     above halation_threshold (in exposed units, so it follows the exposure)
// This all happens to light, before the sensor collects it: a highlight's glare is clipped and noisy like the rest
// of the picture, and the meter sees it.
#define surf sceneDepth
#define blurNear sceneVelocity
#define psfTex sceneHDR

float smudgeAt(vec2 uv) {   // grease: a fixed pattern of wiped streaks and finger marks on the glass
  vec2 a = vec2(u.cam3.x / u.cam3.y, 1.0);
  float f = fbm(uv * a * 2.3 + vec2(3.7, 1.3));
  float streak = fbm(vec2((uv.x * a.x + uv.y * 0.35) * 9.0, uv.y * 1.2) + 11.0);
  float pr = length((uv - vec2(0.68, 0.62)) * a);
  float print = (1.0 - smoothstep(0.0, 0.25, pr)) * (0.6 + 0.4 * sin(pr * 160.0));
  return clamp(smoothstep(0.45, 0.8, f) * 0.8 + smoothstep(0.55, 0.85, streak) * 0.5 + print * 0.6, 0.0, 1.0);
}
void main() {
  vec3 c = texture(inColor, vUV).rgb;
  vec3 near = texture(blurNear, vUV).rgb;
  vec3 psf = texture(psfTex, vUV).rgb / max(u.dip4.y, 1.0);
  vec3 dbgView = vec3(-1.0);
  if (u.env2.z > 0.5) {
    // the surface seen out of focus: 5 taps at the defocus radius; the slope comes from the same taps
    float r = u.env4.z;
    vec2 t = r / vec2(textureSize(surf, 0));
    vec4 m0 = texture(surf, vUV), mE = texture(surf, vUV + vec2(t.x, 0)), mW = texture(surf, vUV - vec2(t.x, 0));
    vec4 mS = texture(surf, vUV + vec2(0, t.y)), mN = texture(surf, vUV - vec2(0, t.y));
    vec4 m = (m0 * 2.0 + mE + mW + mS + mN) / 6.0;
    vec2 slope = vec2(mE.r - mW.r, mS.r - mN.r) / max(r, 1.0);   // height change per map texel
    vec2 off = -slope * 0.04 * u.env4.y;
    float cov = smoothstep(0.02, 0.15, m.r);
    vec3 sharp = texture(inColor, vUV + off).rgb;
    vec3 nearOff = texture(blurNear, vUV + off).rgb;
    c = mix(sharp, nearOff, cov * smoothstep(0.1, 0.6, m.r) * 0.7);
    float smudge = u.env4.x > 0.0 ? u.env4.x * smudgeAt(vUV) : 0.0;
    float s = clamp(smudge * 0.35 + m.a * 0.8 + m.g * 0.12 + cov * 0.1 + m.b * 0.25, 0.0, 0.92);
    vec3 wide = mix(near, psf, 0.65);
    c = mix(c, wide, s);
    c = mix(c, near, m.a * 0.5);                      // fog: contrast loss up close too
    c = c * (1.0 - m.b * 0.25) + psf * m.b * 0.35;    // dust: blocks, and glows when backlit
    if (u.env5.w > 0.5)
      dbgView = vec3(0.0, 0.25, 1.0) * clamp(m.r * 3.0, 0.0, 1.0) + vec3(0.0, 0.8, 0.8) * m.g + vec3(1.0, 0.9, 0.2) * m.b + vec3(m.a) +
                vec3(0.6, 0.4, 0.6) * smudge;
  }
  vec3 hal = vec3(0.0);
  if (u.dip4.w > 0.5) {   // bloom + halation (stage 10's settings; the light is scattered here, before the sensor)
    float g = max(u.dip4.z, 1e-6);   // the exposure gain stage 9 will apply
    vec3 hs = max(near * g - u.dip2.z, 0.0) / g;
    hal = vec3(1.0, 0.32, 0.08) * dot(hs, vec3(0.6, 0.3, 0.1)) * u.dip2.y;
    int dbg = int(u.dip4.x + 0.5);
    if (dbg == 1) c = psf;
    else if (dbg == 2) c = hal * 4.0;
    else c = mix(c, psf, u.dip2.x) + hal;
  }
  if (dbgView.x >= 0.0) c = mix(c * 0.25, dbgView / max(u.dip4.z, 1e-6) * 0.5, 0.85);   // pre-divided by the exposure
  outC = vec4(c, 1.0);
}
