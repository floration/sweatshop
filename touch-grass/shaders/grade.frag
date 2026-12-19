#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 12: colour grading & output (display-referred in, swapchain out) --------------------------------------
// Always runs: it writes the final picture. Contrast and saturation are done on the gamma-encoded image (the way a
// grader sees it), then it goes back to linear for the sRGB swapchain, which encodes it on write.
// If stage 10 is off, whatever reaches here is clipped to 0..1.
// Planned: lift/gamma/gain, curves, 3D LUTs, film emulation, output dithering.
void main() {
  vec3 c = clamp(texture(inColor, vUV).rgb, 0.0, 1.0);
  vec3 g = pow(c, vec3(1.0 / 2.2));
  g = (g - 0.5) * u.post1.x + 0.5;
  float l = luma(g);
  g = mix(vec3(l), g, u.post1.y);
  c = pow(clamp(g, 0.0, 1.0), vec3(2.2));
  outC = vec4(c, 1.0);
}
