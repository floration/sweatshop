#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 7 depth of field, step 2 (at lens_dof_res): scatter-as-gather. Each tap on a disk is a neighbour whose
// own blur circle may reach this pixel; it counts if its circle covers the distance. A tap farther away than this
// pixel can't spread over it by more than this pixel's own blur (no background bleeding onto a sharp foreground),
// a nearer one can (blurred foreground spills over the background, as in a real lens). Each tap's light is spread
// over its circle's area, so a big soft disk doesn't outshine a small sharp one. The disk radius is the largest
// blur in the frame (worked out on the CPU from the focus and the nearest/farthest possible depth); fixed tap
// positions, so it's temporally stable. Alpha = how blurred the result is, for the composite.
// The disk's shape is the aperture's image: an anamorphic lens squeezes it into a tall oval (lens_anamorphic);
// a Petzval's vignetting cuts the discs off toward the edges along the radius (cat's eyes lined up round the
// centre: the swirl, lens_swirl).
const int TAPS = 48;
void main() {
  vec4 c0 = texture(inColor, vUV);
  float R = u.cam0.z;
  vec2 pxUV = 1.0 / u.cam3.xy;   // one output pixel in UV (CoCs are in output pixels)
  vec2 pc = (vUV - 0.5) * vec2(u.cam3.x / u.cam3.y, 1.0);
  float rn = clamp(length(pc) / (0.5 * length(vec2(u.cam3.x / u.cam3.y, 1.0))), 0.0, 1.0);
  vec2 rd = length(pc) > 1e-5 ? normalize(pc) : vec2(1.0, 0.0);
  float sw = u.opt0.z * rn * 0.8, sq = 1.0 / max(u.opt0.x, 1.0);
  float wc = 1.0 / max(abs(c0.a), 1.0) / max(abs(c0.a), 1.0);
  vec3 acc = c0.rgb * wc;
  float wsum = wc, asum = abs(c0.a) * wc;
  for (int i = 0; i < TAPS; i++) {
    float r = sqrt((float(i) + 0.5) / float(TAPS)) * R, th = float(i) * 2.39996323;
    vec2 o = vec2(cos(th), sin(th)) * r;
    o -= rd * dot(o, rd) * sw;
    o.x *= sq;
    vec4 s = texture(inColor, vUV + o * pxUV);
    float coc = abs(s.a);
    if (s.a < c0.a) coc = min(coc, abs(c0.a));        // behind this pixel
    float w = clamp(coc - r + 1.0, 0.0, 1.0) / max(coc, 1.0) / max(coc, 1.0);
    acc += s.rgb * w; wsum += w; asum += coc * w;
  }
  outC = vec4(acc / wsum, asum / wsum);
}
