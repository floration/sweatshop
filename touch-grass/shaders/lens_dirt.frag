#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 7, after depth of field: looking through the dirty front element (src/env.h).
//   inColor = the image, sceneDepth slot = lens surface map, sceneVelocity slot = image blurred at 1/4 res,
//   sceneHDR slot = image blurred at 1/16 res (wide)
// The front element is far out of focus, so everything on it is seen soft (defocus grows as the aperture opens):
//   water   each drop is a small lens: the image behind it is displaced along the drop's surface slope, and
//           seen through a thick drop it is out of focus too
//   scatter smudges, condensation, film and dust scatter part of the light that passes them into a wide halo
//           (veiling glare): image -> mix(image, wide blur, s). Energy conserving, and only visible where there
//           is bright light nearby: the sun, the sky, highlights. Fog also loses contrast close by (1/4 res blur).
//   dust    specks block a little light and glow when something bright is behind them
#define surf sceneDepth
#define blurNear sceneVelocity
#define blurWide sceneHDR

float smudgeAt(vec2 uv) {   // grease: a fixed pattern of wiped streaks and finger marks on the glass
  vec2 a = vec2(u.cam3.x / u.cam3.y, 1.0);
  float f = fbm(uv * a * 2.3 + vec2(3.7, 1.3));
  float streak = fbm(vec2((uv.x * a.x + uv.y * 0.35) * 9.0, uv.y * 1.2) + 11.0);
  float print = smoothstep(0.25, 0.0, length((uv - vec2(0.68, 0.62)) * a)) * (0.6 + 0.4 * sin(length((uv - vec2(0.68, 0.62)) * a) * 160.0));
  return clamp(smoothstep(0.45, 0.8, f) * 0.8 + smoothstep(0.55, 0.85, streak) * 0.5 + print * 0.6, 0.0, 1.0);
}
vec4 surfSoft(vec2 uv, float r) {   // the lens surface seen out of focus
  vec2 t = r / vec2(textureSize(surf, 0));
  return (texture(surf, uv) * 2.0 + texture(surf, uv + vec2(t.x, 0)) + texture(surf, uv - vec2(t.x, 0)) +
          texture(surf, uv + vec2(0, t.y)) + texture(surf, uv - vec2(0, t.y))) / 6.0;
}
void main() {
  float r = u.env4.z;
  vec4 m = surfSoft(vUV, r);
  vec2 ts = 1.0 / vec2(textureSize(surf, 0));
  // water: the surface slope bends the light
  float hx = surfSoft(vUV + vec2(ts.x, 0), r).r - surfSoft(vUV - vec2(ts.x, 0), r).r;
  float hy = surfSoft(vUV + vec2(0, ts.y), r).r - surfSoft(vUV - vec2(0, ts.y), r).r;
  vec2 off = -vec2(hx, hy) * 0.04 * u.env4.y;
  float cov = smoothstep(0.02, 0.15, m.r);
  vec3 sharp = texture(inColor, vUV + off).rgb;
  vec3 near = texture(blurNear, vUV + off).rgb, wide = texture(blurWide, vUV).rgb;
  vec3 c = mix(sharp, near, cov * smoothstep(0.1, 0.6, m.r) * 0.7);
  // scattering
  float smudge = u.env4.x * smudgeAt(vUV);
  float s = clamp(smudge * 0.35 + m.a * 0.8 + m.g * 0.12 + cov * 0.1 + m.b * 0.25, 0.0, 0.92);
  c = mix(c, mix(near, wide, 0.65), s);
  c = mix(c, near, m.a * 0.5);                                    // fog: contrast loss up close too
  c = c * (1.0 - m.b * 0.25) + wide * m.b * 0.35;                 // dust: blocks, and glows when backlit
  if (u.env5.w > 0.5) {
    vec3 v = vec3(0.0, 0.25, 1.0) * clamp(m.r * 3.0, 0.0, 1.0) + vec3(0.0, 0.8, 0.8) * m.g + vec3(1.0, 0.9, 0.2) * m.b + vec3(m.a) + vec3(0.6, 0.4, 0.6) * smudge;
    c = mix(c * 0.25, v, 0.85);
  }
  outC = vec4(c, 1.0);
}
