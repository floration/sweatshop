#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
#include "sensor_common.glsl"
// ---- Stage 8: demosaic -------------------------------------------------------------------------------------------
// Rebuilds RGB from the RGGB mosaic with Malvar-He-Cutler (2004) gradient-corrected bilinear interpolation:
// 5x5 linear filters, 13 reads per pixel. Like a real camera it spreads each photosite's noise into its
// neighbours' missing colours, which is where colour noise comes from, and it zippers / moires a little on
// detail finer than the Bayer pattern (grass at a distance).
// inColor here is the R32F mosaic (texelFetch only).
float raw(ivec2 p) { return texelFetch(inColor, clamp(p, ivec2(0), textureSize(inColor, 0) - 1), 0).r; }

void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  float C = raw(p);
  float N1 = raw(p + ivec2(0, -1)), S1 = raw(p + ivec2(0, 1)), W1 = raw(p + ivec2(-1, 0)), E1 = raw(p + ivec2(1, 0));
  float N2 = raw(p + ivec2(0, -2)), S2 = raw(p + ivec2(0, 2)), W2 = raw(p + ivec2(-2, 0)), E2 = raw(p + ivec2(2, 0));
  float NW = raw(p + ivec2(-1, -1)), NE = raw(p + ivec2(1, -1)), SW = raw(p + ivec2(-1, 1)), SE = raw(p + ivec2(1, 1));
  float axial1 = N1 + S1 + W1 + E1, axial2 = N2 + S2 + W2 + E2, diag = NW + NE + SW + SE;
  // green at a red/blue site
  float gAtRB = (4.0 * C + 2.0 * axial1 - axial2) / 8.0;
  // the other colour at a red/blue site (blue at red, red at blue)
  float xAtRB = (6.0 * C + 2.0 * diag - 1.5 * axial2) / 8.0;
  // at a green site: the colour in the same row, and the colour in the same column
  float rowC = (5.0 * C + 4.0 * (W1 + E1) - (W2 + E2) - diag + 0.5 * (N2 + S2)) / 8.0;
  float colC = (5.0 * C + 4.0 * (N1 + S1) - (N2 + S2) - diag + 0.5 * (W2 + E2)) / 8.0;
  int c = bayerChannel(p);
  vec3 rgb;
  if (c == 0) rgb = vec3(C, gAtRB, xAtRB);
  else if (c == 2) rgb = vec3(xAtRB, gAtRB, C);
  else if ((p.y & 1) == 0) rgb = vec3(rowC, C, colC);   // green in a red row
  else rgb = vec3(colC, C, rowC);                       // green in a blue row
  outC = vec4(max(rgb, 0.0), 1.0);
}
