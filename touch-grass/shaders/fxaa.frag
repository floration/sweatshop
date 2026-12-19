#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// Stage 5 anti-aliasing, FXAA (src/video.h; after Lottes' FXAA 3.11, quality preset ~12): finds edges by local
// luma contrast, walks along each edge to its ends, and blends across it by how far the pixel sits from the
// edge's middle. Single frame, no history: cheap and steady, but it can't fix sub-pixel shimmer the way TAA does.
// Works on tone-mapped luma (c / (1 + c)) so it sees the edges as the screen will.
float maxc(vec3 c) { return max(c.r, max(c.g, c.b)); }
float L(vec2 uv) { vec3 c = max(texture(inColor, uv).rgb, 0.0); return sqrt(luma(c / (1.0 + maxc(c)))); }
void main() {
  vec2 px = 1.0 / vec2(textureSize(inColor, 0));
  vec3 rgbM = texture(inColor, vUV).rgb;
  float lM = L(vUV), lN = L(vUV + vec2(0, -px.y)), lS = L(vUV + vec2(0, px.y)), lE = L(vUV + vec2(px.x, 0)), lW = L(vUV + vec2(-px.x, 0));
  float mx = max(lM, max(max(lN, lS), max(lE, lW))), mn = min(lM, min(min(lN, lS), min(lE, lW)));
  float range = mx - mn;
  if (range < max(0.0312, mx * 0.125)) { outC = vec4(rgbM, 1.0); return; }
  float lNW = L(vUV + vec2(-px.x, -px.y)), lNE = L(vUV + vec2(px.x, -px.y)), lSW = L(vUV + vec2(-px.x, px.y)), lSE = L(vUV + vec2(px.x, px.y));
  // sub-pixel aliasing amount
  float avg = (2.0 * (lN + lS + lE + lW) + lNW + lNE + lSW + lSE) / 12.0;
  float sub = clamp(abs(avg - lM) / range, 0.0, 1.0);
  sub = smoothstep(0.0, 1.0, sub); sub = sub * sub * 0.75;
  // edge direction
  float eH = abs(lNW + lNE - 2.0 * lN) + 2.0 * abs(lW + lE - 2.0 * lM) + abs(lSW + lSE - 2.0 * lS);
  float eV = abs(lNW + lSW - 2.0 * lW) + 2.0 * abs(lN + lS - 2.0 * lM) + abs(lNE + lSE - 2.0 * lE);
  bool horz = eH >= eV;
  float l1 = horz ? lN : lW, l2 = horz ? lS : lE;
  float g1 = abs(l1 - lM), g2 = abs(l2 - lM);
  float step = horz ? px.y : px.x;
  float lEdge, grad;
  if (g1 >= g2) { step = -step; lEdge = 0.5 * (l1 + lM); grad = g1; } else { lEdge = 0.5 * (l2 + lM); grad = g2; }
  vec2 uvE = vUV + (horz ? vec2(0.0, step * 0.5) : vec2(step * 0.5, 0.0));
  vec2 dir = horz ? vec2(px.x, 0.0) : vec2(0.0, px.y);
  // walk both ways along the edge until the luma leaves the edge's
  const float STEPS[10] = float[](1.0, 1.0, 1.0, 1.0, 1.5, 2.0, 2.0, 2.0, 4.0, 8.0);
  float thr = grad * 0.25;
  vec2 p1 = uvE - dir, p2 = uvE + dir;
  float e1 = L(p1) - lEdge, e2 = L(p2) - lEdge;
  bool d1 = abs(e1) >= thr, d2 = abs(e2) >= thr;
  for (int i = 1; i < 10 && !(d1 && d2); i++) {
    if (!d1) { p1 -= dir * STEPS[i]; e1 = L(p1) - lEdge; d1 = abs(e1) >= thr; }
    if (!d2) { p2 += dir * STEPS[i]; e2 = L(p2) - lEdge; d2 = abs(e2) >= thr; }
  }
  float dist1 = horz ? vUV.x - p1.x : vUV.y - p1.y, dist2 = horz ? p2.x - vUV.x : p2.y - vUV.y;
  bool near1 = dist1 < dist2;
  float dist = min(dist1, dist2), len = dist1 + dist2;
  // only blend if the nearer end's luma moves the same way as this pixel relative to the edge
  bool good = ((near1 ? e1 : e2) < 0.0) != (lM - lEdge < 0.0);
  float off = good ? 0.5 - dist / len : 0.0;
  off = max(off, sub);
  vec2 uv = vUV + (horz ? vec2(0.0, off * step) : vec2(off * step, 0.0));
  outC = vec4(texture(inColor, uv).rgb, 1.0);
}
