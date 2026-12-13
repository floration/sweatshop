#version 450
// Everything ends up in a fixed 32-colour (5-bit) palette. Alpha becomes a 4x4 ordered dither (pixels are fully on
// or off), and colours between palette entries (shaded walls, fades) are dithered to their nearest palette colours.
layout(location = 0) in vec4 col;
layout(location = 0) out vec4 o;
const float B[16] = float[](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5);
const vec3 PAL[32] = vec3[](
  vec3(11, 10, 18), vec3(26, 26, 46), vec3(43, 45, 66), vec3(61, 64, 91),
  vec3(87, 90, 122), vec3(141, 143, 168), vec3(201, 203, 217), vec3(244, 244, 240),
  vec3(29, 43, 83), vec3(41, 88, 184), vec3(74, 140, 255), vec3(143, 211, 255),
  vec3(58, 26, 46), vec3(126, 37, 83), vec3(195, 38, 75), vec3(255, 84, 104),
  vec3(90, 42, 18), vec3(171, 82, 54), vec3(255, 138, 61), vec3(255, 207, 74),
  vec3(255, 243, 168), vec3(16, 51, 31), vec3(31, 107, 58), vec3(79, 184, 74),
  vec3(166, 227, 107), vec3(232, 183, 150), vec3(154, 106, 79), vec3(107, 63, 160),
  vec3(179, 122, 230), vec3(19, 74, 74), vec3(42, 161, 152), vec3(255, 119, 168));
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy) & 3;
  float t = (B[p.y * 4 + p.x] + 0.5) / 16.0;
  if (col.a < t) discard;
  vec3 c = col.rgb * 255.0 + (t - 0.5) * 18.0;
  float best = 1e9; vec3 bc = PAL[0];
  for (int i = 0; i < 32; i++) {
    vec3 d = c - PAL[i];
    float e = dot(d * d, vec3(0.30, 0.55, 0.15));
    if (e < best) { best = e; bc = PAL[i]; }
  }
  o = vec4(bc / 255.0, 1.0);
}
