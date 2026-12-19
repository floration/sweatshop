#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// After the TAA resolve (src/video.h): a light contrast-adaptive sharpen (in the spirit of AMD's CAS) to give back
// what the history's resampling softens. The amount drops where the neighbourhood already has strong contrast,
// so edges don't ring and bright highlights don't get halos. Done on a copy, so the history itself stays unsharpened
// (sharpening it would compound frame after frame).
// pc.p.x: strength 0..1
layout(push_constant) uniform PC { vec4 p; } pc;
float maxc(vec3 c) { return max(c.r, max(c.g, c.b)); }
vec3 tm(vec3 c) { return c / (1.0 + maxc(c)); }
vec3 itm(vec3 c) { return c / max(1.0 - maxc(c), 1e-4); }
void main() {
  vec2 px = 1.0 / vec2(textureSize(inColor, 0));
  vec3 c = tm(max(texture(inColor, vUV).rgb, 0.0));
  vec3 n = tm(max(texture(inColor, vUV + vec2(0.0, -px.y)).rgb, 0.0)), s = tm(max(texture(inColor, vUV + vec2(0.0, px.y)).rgb, 0.0));
  vec3 e = tm(max(texture(inColor, vUV + vec2(px.x, 0.0)).rgb, 0.0)), w = tm(max(texture(inColor, vUV + vec2(-px.x, 0.0)).rgb, 0.0));
  vec3 mn = min(c, min(min(n, s), min(e, w))), mx = max(c, max(max(n, s), max(e, w)));
  // CAS: the headroom to clipping in either direction sets how much sharpening this pixel can take
  vec3 amp = sqrt(clamp(min(mn, 1.0 - mx) / max(mx, 1e-4), 0.0, 1.0));
  vec3 k = -amp * mix(0.125, 0.2, pc.p.x) * pc.p.x;   // negative lobe weight per neighbour
  vec3 r = (c + (n + s + e + w) * k) / (1.0 + 4.0 * k);
  outC = vec4(itm(clamp(r, 0.0, 0.999)), 1.0);
}
