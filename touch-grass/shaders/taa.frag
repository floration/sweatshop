#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 5 anti-aliasing, TAA (src/video.h). The scene is rendered a sub-pixel step off every frame (Halton 2,3
// over 8 frames, jitterClip in common.glsl); this pass blends each new frame into a running history, so over a few
// frames every pixel sees its whole area: edges and the grass's thin blades stop crawling and shimmering.
//   reprojection  the history is fetched where this pixel was last frame (velocity of the nearest surface in the
//                 3x3 neighbourhood, so moving edges carry their own motion), with a Catmull-Rom filter so the
//                 resampling doesn't blur it frame after frame
//   rejection     the history is clipped to the colour range of this frame's neighbourhood (variance clipping in
//                 YCoCg): what the scene no longer contains (disocclusion, lighting changes) can't ghost
//   blending      in a tone-mapped space (c / (1 + max)), so a few very bright samples can't dominate (no fireflies
//                 smearing); faster motion lets more of the new frame in (less trailing)
// inColor = this frame (HDR), sceneDepth = linear depth, sceneVelocity = motion, sceneHDR = last frame's result.
// pc.p: history valid (0/1), the new frame's weight, 0, 0
layout(push_constant) uniform PC { vec4 p; } pc;

float maxc(vec3 c) { return max(c.r, max(c.g, c.b)); }
vec3 tm(vec3 c) { return c / (1.0 + maxc(c)); }
vec3 itm(vec3 c) { return c / max(1.0 - maxc(c), 1e-4); }
vec3 toYCoCg(vec3 c) { return vec3(0.25 * c.r + 0.5 * c.g + 0.25 * c.b, 0.5 * c.r - 0.5 * c.b, -0.25 * c.r + 0.5 * c.g - 0.25 * c.b); }
vec3 toRGB(vec3 y) { return vec3(y.x + y.y - y.z, y.x + y.z, y.x - y.y - y.z); }

// Catmull-Rom from 5 bilinear taps (the corners of the 4x4 kernel dropped; Jimenez 2016)
vec3 historyAt(vec2 uv) {
  vec2 sz = vec2(textureSize(sceneHDR, 0)), inv = 1.0 / sz;
  vec2 sp = uv * sz, tc = floor(sp - 0.5) + 0.5, f = sp - tc;
  vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f)), w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
  vec2 w2 = f * (0.5 + f * (2.0 - 1.5 * f)), w3 = f * f * (-0.5 + 0.5 * f);
  vec2 w12 = w1 + w2, o12 = w2 / w12;
  vec2 t0 = (tc - 1.0) * inv, t3 = (tc + 2.0) * inv, t12 = (tc + o12) * inv;
  vec3 r = texture(sceneHDR, vec2(t12.x, t0.y)).rgb * w12.x * w0.y +
           texture(sceneHDR, vec2(t0.x, t12.y)).rgb * w0.x * w12.y +
           texture(sceneHDR, vec2(t12.x, t12.y)).rgb * w12.x * w12.y +
           texture(sceneHDR, vec2(t3.x, t12.y)).rgb * w3.x * w12.y +
           texture(sceneHDR, vec2(t12.x, t3.y)).rgb * w12.x * w3.y;
  float ws = w12.x * w0.y + w0.x * w12.y + w12.x * w12.y + w3.x * w12.y + w12.x * w3.y;
  return max(r / ws, 0.0);
}

void main() {
  vec2 px = 1.0 / vec2(textureSize(inColor, 0));
  vec3 m1 = vec3(0.0), m2 = vec3(0.0), c0 = vec3(0.0);
  float dmin = 1e30;
  vec2 dOff = vec2(0.0);
  for (int j = -1; j <= 1; j++)
    for (int i = -1; i <= 1; i++) {
      vec2 o = vec2(i, j) * px;
      vec3 s = toYCoCg(tm(max(texture(inColor, vUV + o).rgb, 0.0)));
      m1 += s; m2 += s * s;
      if (i == 0 && j == 0) c0 = s;
      float d = texture(sceneDepth, vUV + o).r;
      if (d < dmin) { dmin = d; dOff = o; }
    }
  vec2 vel = texture(sceneVelocity, vUV + dOff).rg;
  vec2 puv = vUV - vel;
  if (pc.p.x < 0.5 || puv.x < 0.0 || puv.y < 0.0 || puv.x > 1.0 || puv.y > 1.0) {   // nothing to blend with
    outC = vec4(itm(toRGB(c0)), 1.0);
    return;
  }
  vec3 mu = m1 / 9.0, sig = sqrt(max(m2 / 9.0 - mu * mu, 0.0));
  vec3 h = toYCoCg(tm(historyAt(puv)));
  // clip (not clamp) toward the neighbourhood's centre: keeps the history's colour direction, no hue shifts
  vec3 ext = 1.25 * sig + 1e-4, d = h - mu, a = abs(d / ext);
  float m = max(a.x, max(a.y, a.z));
  if (m > 1.0) h = mu + d / m;
  float speed = length(vel / px);   // pixels per frame
  float w = clamp(pc.p.y + speed * 0.01, pc.p.y, 0.5);
  outC = vec4(itm(toRGB(mix(h, c0, w))), 1.0);
}
