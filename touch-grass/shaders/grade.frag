#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// ---- Stage 12: colour grading & output (display-referred in, swapchain out) --------------------------------------
// Always runs: it writes the final picture. The grade is done like a colourist does it, mostly on the gamma-encoded
// image:
//   warm/cool + tint      luma-neutral channel gains (linear)
//   lift / gamma / gain   shadows, midtones, highlights
//   contrast              around mid grey
//   split toning          a hue added to the shadows and another to the highlights
//   saturation, vibrance  vibrance raises saturation more where there's little of it
//   dither                an 8x8 ordered (Bayer) pattern of +-half a code value before the 8-bit swapchain, so
//                         smooth gradients don't band. A fixed pattern, so it doesn't shimmer.
// If stage 10 is off, whatever reaches here is clipped to 0..1.
const float BAYER8[64] = float[64](0, 32, 8, 40, 2, 34, 10, 42, 48, 16, 56, 24, 50, 18, 58, 26, 12, 44, 4, 36, 14, 46, 6, 38,
  60, 28, 52, 20, 62, 30, 54, 22, 3, 35, 11, 43, 1, 33, 9, 41, 51, 19, 59, 27, 49, 17, 57, 25, 15, 47, 7, 39, 13, 45, 5, 37,
  63, 31, 55, 23, 61, 29, 53, 21);
// sky_debug 1: the sky's tables, top right (a simple exposure + Reinhard, display-encoded): the transmittance LUT,
// the sky-view LUT, and the sky light facing down / up
vec3 skyDebug(vec3 g) {
  float k = u.cam3.y / 1080.0;
  vec2 px = gl_FragCoord.xy, o = vec2(u.cam3.x - 20.0 * k, 20.0 * k);
  vec2 sT = vec2(256.0, 64.0) * k * 1.5, sV = vec2(192.0, 108.0) * k * 2.0;
  vec2 q = (px - vec2(o.x - sT.x, o.y)) / sT;
  if (all(greaterThanEqual(q, vec2(0.0))) && all(lessThan(q, vec2(1.0)))) return pow(texture(skyTransLUT, q).rgb, vec3(1.0 / 2.2));
  q = (px - vec2(o.x - sV.x, o.y + sT.y + 10.0 * k)) / sV;
  if (all(greaterThanEqual(q, vec2(0.0))) && all(lessThan(q, vec2(1.0)))) {
    vec3 c = texture(skyViewLUT, vec2(q.x, 1.0 - q.y)).rgb * u.sky0.y * 2.0;
    return pow(c / (1.0 + c), vec3(1.0 / 2.2));
  }
  float y = o.y + sT.y + sV.y + 20.0 * k;
  q = (px - vec2(o.x - sV.x, y)) / vec2(sV.x, 24.0 * k);
  if (all(greaterThanEqual(q, vec2(0.0))) && all(lessThan(q, vec2(1.0)))) {
    vec3 c = skyAmbient(q.x < 0.5 ? -1.0 : 1.0) * 2.0;
    return pow(c / (1.0 + c), vec3(1.0 / 2.2));
  }
  y += 34.0 * k;
  vec2 sS = vec2(160.0) * k;   // cloud shadow map (white = sunlit)
  q = (px - vec2(o.x - sS.x, y)) / sS;
  if (u.cld1.w > 0.5 && all(greaterThanEqual(q, vec2(0.0))) && all(lessThan(q, vec2(1.0)))) return vec3(texture(cloudShadowMap, q).r);
  y += sS.y + 10.0 * k;
  vec2 sI = vec2(256.0, 128.0) * k;   // IBL: the capture, then the irradiance
  for (int l = 0; l < 2; l++) {
    q = (px - vec2(o.x - sI.x, y)) / sI;
    if (u.cld5.y > 0.5 && all(greaterThanEqual(q, vec2(0.0))) && all(lessThan(q, vec2(1.0)))) {
      vec3 c = texture(iblMap, vec3(q, l == 0 ? 0.0 : 5.0)).rgb * 2.0;
      return pow(c / (1.0 + c), vec3(1.0 / 2.2));
    }
    y += sI.y + 10.0 * k;
  }
  return g;
}
void main() {
  vec3 c = clamp(texture(inColor, vUV).rgb, 0.0, 1.0) * u.grd4.rgb;
  vec3 g = pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2));
  g = u.grd1.z * (g + u.grd1.x * (1.0 - g));                          // gain, lift
  g = pow(max(g, 0.0), vec3(1.0 / u.grd1.y));                         // gamma
  g = (g - 0.46) * u.grd0.x + 0.46;                                    // contrast around mid grey (0.18 encoded)
  float l = luma(clamp(g, 0.0, 1.0));
  g += u.grd2.rgb * (1.0 - smoothstep(0.0, 0.5, l)) + u.grd3.rgb * smoothstep(0.5, 1.0, l);
  l = luma(g);
  float sat = max(g.r, max(g.g, g.b)) - min(g.r, min(g.g, g.b));
  g = mix(vec3(l), g, u.grd0.y * (1.0 + u.grd0.z * (1.0 - clamp(sat * 2.0, 0.0, 1.0))));
  if (u.grd0.w > 0.5) {
    ivec2 p = ivec2(gl_FragCoord.xy) & 7;
    g += (BAYER8[p.y * 8 + p.x] + 0.5) / 64.0 / 255.0 - 0.5 / 255.0;
  }
  if (u.sky2.w > 0.5 && u.sky0.x > 0.5) g = skyDebug(g);
  outC = vec4(pow(clamp(g, 0.0, 1.0), vec3(2.2)), 1.0);
}
