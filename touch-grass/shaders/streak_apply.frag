#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 7: the streak and the smear (streak.frag) added to the image, before the sensor clips it.
//   inColor = image, sceneDepth slot = horizontal streak, sceneVelocity slot = vertical smear (1/4 res)
// Both are a share of the light moved somewhere else, so the image loses what the streak gains (energy conserving):
// a bright sun throws a long line, ordinary daylight only a veil far too faint to see.
#define streakTex sceneDepth
#define smearTex sceneVelocity
void main() {
  vec3 c = texture(inColor, vUV).rgb;
  float ks = u.opt0.y * 0.012, km = u.opt1.y * 0.02;
  if (ks > 0.0) c = c * (1.0 - ks) + texture(streakTex, vUV).rgb * ks * vec3(0.45, 0.7, 1.3);   // coatings tint it blue
  if (km > 0.0) c = c * (1.0 - km) + texture(smearTex, vUV).rgb * km;   // the column's average, top to bottom
  outC = vec4(c, 1.0);
}
