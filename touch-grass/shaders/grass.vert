#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// One instance = one blade, built here from nothing (no vertex buffer). The field is cut into square tiles; the CPU
// culls tiles and draws each one with enough instances for its nearest point. Blade i of a tile sits at point i of
// the R2 low-discrepancy sequence, so any first-N subset of blades is spread evenly: far away a tile simply draws
// fewer of them, and each blade decides from its own distance whether it is still in (shrinking out near the cut,
// and widening to keep the lawn covered). Wind after GPU Gems ch.7: travelling sine waves plus a scrolling gust
// noise, stronger toward the tip; the blade bends on a quadratic curve and keeps roughly its length.
layout(push_constant) uniform PC { vec4 tile; vec4 lod; } pc;   // tile: x0, z0, index, blades in a full tile; lod.x: segments

layout(location = 0) out vec2 vUV;
layout(location = 1) out vec3 vPos;
layout(location = 2) out vec3 vN;
layout(location = 3) out vec3 vT;
layout(location = 4) out vec3 vB;
layout(location = 5) out vec4 vTint;     // rgb tint, ambient occlusion
layout(location = 6) flat out float vLayer;
layout(location = 7) out float vH;        // 0 base .. 1 tip

void main() {
  uint i = uint(gl_InstanceIndex);
  uint tileIdx = uint(pc.tile.z);
  float maxN = pc.tile.w;
  float ts = u.gE.z;
  uint seed = pcg(tileIdx * 9781u + 17u);
  // R2 sequence in 32-bit fixed point (exact), shifted per tile
  uvec2 q = uvec2(i) * uvec2(3242174889u, 2447445413u) + uvec2(seed, pcg(seed));
  vec2 f = vec2(q) * (1.0 / 4294967296.0);
  uint id = tileIdx * 65536u + i;
  vec2 xz = pc.tile.xy + f * ts;

  float d = length(vec3(xz.x, 0.0, xz.y) - u.camPos.xyz);
  float lodD = u.gB.x;
  float keep = clamp((lodD * lodD) / max(d * d, 1e-4), u.gB.y, 1.0);
  float rank = (float(i) + 0.5) / maxN;
  if (rank > keep) { gl_Position = vec4(0.0, 0.0, -2.0, 1.0); return; }
  float fadeIn = smoothstep(keep, keep * 0.8, rank);
  float wideK = min(inversesqrt(keep), u.gB.z);

  float hA = h01(id * 4u), hB = h01(id * 4u + 1u), hC = h01(id * 4u + 2u), hD = h01(id * 4u + 3u);
  float ang = hA * 6.2831853;
  vec3 fdir = vec3(sin(ang), 0.0, cos(ang));     // card normal
  vec3 rdir = vec3(cos(ang), 0.0, -sin(ang));    // across the blade
  float len = u.gA.x * (1.0 + (hB * 2.0 - 1.0) * u.gA.y) * fadeIn;
  float layer = u.gE.x < 0.0 ? min(floor(hC * 3.0), 2.0) : u.gE.x;

  // tip displacement: random lean, wind, gusts, flutter, players
  vec3 D = fdir * ((hD * 2.0 - 1.0) * u.gB.w);
  vec2 wd = u.w0.xy;
  float t = u.camPos.w;
  float k = 6.2831853 / max(u.w1.x, 0.01);
  float wave = 0.55 + 0.45 * sin((dot(xz, wd) - t * u.w0.w) * k + hA * 0.6);
  float gust = fbm((xz - wd * t * u.w0.w) / max(u.w1.z, 0.01));
  gust = smoothstep(0.35, 0.8, gust);
  vec2 wv = wd * (u.w0.z * wave + u.w1.y * gust);
  D += vec3(wv.x, 0.0, wv.y);
  D += fdir * (u.w1.w * sin(t * (6.0 + hB * 5.0) + hA * 40.0) * (0.3 + u.w0.z + gust * u.w1.y));
  float ao = 1.0;
  for (int p = 0; p < 8; p++) {
    vec4 pl = u.players[p];
    if (pl.w <= 0.0) continue;
    vec2 v = xz - pl.xz;
    float dl = length(v);
    float r = u.tr.x + pl.w;
    if (pl.y < 0.4 && dl < r) {
      float push = (1.0 - dl / r) * u.tr.y * (1.0 - pl.y / 0.4);
      vec2 nv = dl > 1e-4 ? v / dl : vec2(1.0, 0.0);
      D += vec3(nv.x, 0.0, nv.y) * push * 1.6;
    }
    // soft contact shadow under each pill
    float sh = smoothstep(pl.w * 2.2, pl.w * 0.4, dl) * clamp(1.0 - pl.y / 2.0, 0.0, 1.0);
    ao *= 1.0 - 0.55 * sh;
  }
  float dlen = length(D);
  if (dlen > 0.92) D *= 0.92 / dlen;
  D *= len;
  float hv = sqrt(max(len * len - dot(D, D) * 0.75, 0.04 * len * len));

  int segs = int(pc.lod.x);
  int vi = gl_VertexIndex;
  float side = float(vi & 1);
  float s = float(vi >> 1) / float(segs);
  vec3 base = vec3(xz.x, 0.0, xz.y);
  vec3 c = base + vec3(0.0, hv * s, 0.0) + D * (s * s);
  vec3 tang = normalize(vec3(0.0, hv, 0.0) + D * (2.0 * s));
  float w = u.gA.z * wideK;
  vec3 pos = c + rdir * ((side - 0.5) * w);
  vec3 n = normalize(cross(rdir, tang));

  // colour variation: per blade, and big soft lawn patches
  float lawnP = fbm(xz * 0.12 + 3.7) - 0.5;
  float br = 1.0 + (h01(id * 7u + 5u) - 0.5) * 2.0 * u.gC.y + lawnP * 2.0 * u.gC.z;
  vec3 tint = vec3(br) * mix(vec3(1.0), vec3(1.12, 1.0, 0.7), clamp(lawnP * u.gC.z * 4.0 + (h01(id * 3u + 9u) - 0.5) * u.gC.y, 0.0, 1.0));
  float aoB = mix(1.0 - u.gC.w, 1.0, pow(s, 0.8));

  float mow = u.gC.x;
  vUV = vec2(side, 1.0 - s * (1.0 - mow));
  vPos = pos;
  vN = n; vT = rdir; vB = tang;
  vTint = vec4(tint, aoB * ao);
  vLayer = layer;
  vH = s;
  gl_Position = u.viewProj * vec4(pos, 1.0);
}
