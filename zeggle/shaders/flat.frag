#version 450
// 1-bit output: alpha is turned into a 4x4 ordered (Bayer) dither, so every pixel is fully on or off.
layout(location = 0) in vec4 col;
layout(location = 0) out vec4 o;
const float B[16] = float[](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5);
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy) & 3;
  float t = (B[p.y * 4 + p.x] + 0.5) / 16.0;
  if (col.a < t) discard;
  o = vec4(col.rgb, 1.0);
}
