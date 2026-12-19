#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 8, before the photosites: the shutter. The sensor integrates light while the shutter is open, and a
// rolling shutter reads its rows one after another (top first), so each row's exposure starts a little later.
// The scene is rendered at one instant; the velocity buffer says where each pixel's content is moving (UV per
// frame), so the light a photosite collects at time tau (frames from the render) is what is at uv - v * tau.
//   row read time:   tau_row = (y - 0.5) * readout     (frames; the middle row is the render's instant)
//   exposure:        tau in [tau_row - shutter/2, tau_row + shutter/2], sampled with shutter_taps fixed taps
// So a slow shutter gives motion blur exactly as long as the camera would record, and a fast pan with a slow
// readout skews verticals (rolling shutter). Global shutter = sensor_readout 0.
void main() {
  vec2 v = velocityAt(vUV);
  float rowT = (vUV.y - 0.5) * u.cam1.y;
  vec2 base = vUV - v * rowT;
  vec2 len = v * u.cam1.x;
  float lp = length(len * u.cam3.xy);
  float maxPx = 0.12 * u.cam3.x;             // keep a flick of the mouse from smearing the whole screen
  if (lp > maxPx) { len *= maxPx / lp; lp = maxPx; }
  int n = lp < 1.0 ? 1 : int(clamp(u.cam1.z, 2.0, 24.0));   // under a pixel of blur: one tap
  vec3 acc = vec3(0.0);
  for (int i = 0; i < n; i++) {
    float f = n == 1 ? 0.0 : (float(i) + 0.5) / float(n) - 0.5;
    acc += texture(inColor, base - len * f).rgb;
  }
  outC = vec4(acc / float(n), 1.0);
}
