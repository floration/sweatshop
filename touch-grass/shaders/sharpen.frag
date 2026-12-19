#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 10, last step: in-camera sharpening. An unsharp mask on luma in the gamma-encoded image (where a camera's
// processor does it): detail = luma - blurred luma (a 3x3 Gaussian at sharpen_radius). Coring drops detail below
// sharpen_coring so the sensor's noise isn't amplified; the result may overshoot the local min/max only by
// sharpen_halo of the local range, which is what decides how strong the edge halos are. Colour is scaled with
// the luma so it doesn't shift hue.
float yg(vec2 uv) { return pow(max(luma(texture(inColor, uv).rgb), 0.0), 1.0 / 2.2); }
void main() {
  vec3 c = texture(inColor, vUV).rgb;
  vec2 t = u.dip3.y / u.cam3.xy;
  float y0 = yg(vUV);
  float n = yg(vUV + vec2(0, -t.y)), s = yg(vUV + vec2(0, t.y)), w = yg(vUV + vec2(-t.x, 0)), e = yg(vUV + vec2(t.x, 0));
  float nw = yg(vUV + vec2(-t.x, -t.y)), ne = yg(vUV + vec2(t.x, -t.y)), sw = yg(vUV + vec2(-t.x, t.y)), se = yg(vUV + vec2(t.x, t.y));
  float blur = (4.0 * y0 + 2.0 * (n + s + w + e) + nw + ne + sw + se) / 16.0;
  float detail = y0 - blur;
  float core = u.dip3.z;
  detail = sign(detail) * max(abs(detail) - core, 0.0);
  float lo = min(min(min(n, s), min(w, e)), y0), hi = max(max(max(n, s), max(w, e)), y0);
  float halo = (hi - lo) * u.dip3.w;
  float ys = clamp(y0 + detail * u.dip3.x * 2.0, lo - halo, hi + halo);
  if (int(u.dip4.x + 0.5) == 4) { outC = vec4(vec3(pow(clamp(0.5 + (ys - y0) * 8.0, 0.0, 1.0), 2.2)), 1.0); return; }
  float k = pow(max(ys, 0.0), 2.2) / max(pow(y0, 2.2), 1e-5);
  outC = vec4(clamp(c * (y0 > 1e-4 ? k : 1.0) + (y0 > 1e-4 ? 0.0 : pow(max(ys, 0.0), 2.2)), 0.0, 1.0), 1.0);
}
