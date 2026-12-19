#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 4 volumetrics, step 1 (half res): how much of the air along this view ray can see the sun. Marched in
// screen space toward the sun's position (env1.xy) over the sky mask from the depth buffer (sky = the sun gets
// through): a pill or anything else in front of the sun casts a shaft of shadow into the haze. 40 fixed taps with
// exponential decay (closer occluders count more), no jitter, so it's stable. Only meaningful when the sun is on or
// near the screen; volumetrics.frag fades it out otherwise.
// With volumetric clouds (sceneHDR slot = their transmittance in a), sky pixels let through only what the clouds
// do: sunbeams through the gaps. Relative to the clouds at the sun itself, because the cloud shadow at the camera
// already dims the sun in volumetrics.frag.
void main() {
  vec2 toSun = u.env1.xy - vUV;
  const int N = 40;
  bool cl = u.cld1.w > 0.5;
  float acc = 0.0, wsum = 0.0, w = 1.0;
  for (int i = 0; i < N; i++) {
    vec2 uv = vUV + toSun * (float(i) + 0.5) / float(N);
    bool out_ = uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0;
    float lit = out_ ? 1.0 : step(5e4, texture(sceneDepth, uv).r);
    if (cl && !out_) lit *= texture(sceneHDR, uv).a;
    acc += lit * w; wsum += w; w *= 0.96;
  }
  float s = acc / wsum;
  if (cl) s = min(s / max(texture(sceneHDR, clamp(u.env1.xy, vec2(0.0), vec2(1.0))).a, 0.05), 1.5);
  outC = vec4(s, 0.0, 0.0, 1.0);
}
