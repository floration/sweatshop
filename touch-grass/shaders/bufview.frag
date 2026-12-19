#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Debug view of the stage 5 buffers (show_buffer cvar). Takes the place of stage 12 and writes straight to the screen.
//   1 depth       log scale: white near, black at ~1 km, sky dark blue
//   2 velocity    hue = direction, brightness = speed (scaled by velocity_view_scale), grey = still
//   3 raw HDR     the scene radiance before any post effect, simple Reinhard so it fits on screen
//   4 overexposure  raw HDR with everything above 1.0 in red, above 16 in magenta
void main() {
  int mode = int(u.dbg.x + 0.5);
  vec3 c;
  if (mode == 1) {
    float z = depthAt(vUV);
    c = z >= 9e4 ? vec3(0.02, 0.03, 0.12) : vec3(1.0 - clamp(log2(1.0 + z) / log2(1001.0), 0.0, 1.0));
  } else if (mode == 2) {
    vec2 v = velocityAt(vUV) * u.fogP.yz;   // in pixels per frame
    float sp = length(v) * u.dbg.y * 0.01;
    float a = atan(v.y, v.x) / 6.2831853 + 0.5;
    vec3 hue = clamp(abs(fract(a + vec3(0.0, 2.0 / 3.0, 1.0 / 3.0)) * 6.0 - 3.0) - 1.0, 0.0, 1.0);
    c = mix(vec3(0.2), hue, clamp(sp, 0.0, 1.0)) * (0.4 + 0.6 * clamp(sp, 0.0, 1.0));
  } else {
    vec3 h = texture(sceneHDR, vUV).rgb;
    c = h / (1.0 + luma(h));
    if (mode == 4) {
      float m = max(h.r, max(h.g, h.b));
      if (m > 16.0) c = vec3(1.0, 0.0, 1.0);
      else if (m > 1.0) c = vec3(1.0, 0.0, 0.0);
    }
  }
  outC = vec4(c, 1.0);
}
