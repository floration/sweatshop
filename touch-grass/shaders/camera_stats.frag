#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// What the camera's control loops measure (src/camera.h), one RGBA32F texel per cell, copied back to the CPU.
// It reads the image the lens forms on the sensor (after focus, before the sensor and exposure).
//   rows 0-17   meter grid, 32 x 18 cells over the frame: mean linear RGB, brightest luma in the cell
//   rows 18-19  the 64 cells of the 8 x 8 AF zone grid: focus contrast (gradient energy / brightness^2),
//               mean luma, mean dioptres (1 / depth), nearest dioptres
// Fixed sample positions (no jitter), so the numbers only change when the picture does.
void main() {
  ivec2 c = ivec2(gl_FragCoord.xy);
  if (c.y < 18) {
    vec2 cell = vec2(1.0 / 32.0, 1.0 / 18.0), o = vec2(c) * cell;
    vec3 sum = vec3(0.0);
    float mx = 0.0;
    for (int j = 0; j < 8; j++)
      for (int i = 0; i < 8; i++) {
        vec3 s = max(texture(inColor, o + (vec2(i, j) + 0.5) / 8.0 * cell).rgb, 0.0);
        sum += s; mx = max(mx, luma(s));
      }
    outC = vec4(sum / 64.0, mx);
    return;
  }
  int k = (c.y - 18) * 32 + c.x;
  ivec2 a = ivec2(k % 8, k / 8);
  vec2 cs = (u.cam2.zw - u.cam2.xy) / 8.0, o = u.cam2.xy + vec2(a) * cs;
  vec2 px = 1.0 / vec2(textureSize(inColor, 0));
  float e = 0.0, l = 0.0, ds = 0.0, dm = 0.0;
  for (int j = 0; j < 6; j++)
    for (int i = 0; i < 6; i++) {
      vec2 uv = o + (vec2(i, j) + 0.5) / 6.0 * cs;
      float l0 = luma(texture(inColor, uv).rgb);
      float lx = luma(texture(inColor, uv + vec2(px.x, 0.0)).rgb), ly = luma(texture(inColor, uv + vec2(0.0, px.y)).rgb);
      e += (lx - l0) * (lx - l0) + (ly - l0) * (ly - l0);
      l += l0;
      float d = 1.0 / max(texture(sceneDepth, uv).r, 0.05);
      ds += d; dm = max(dm, d);
    }
  l /= 36.0; e /= 36.0;
  outC = vec4(e / (l * l + 1e-4), l, ds / 36.0, dm);
}
