#version 450
#extension GL_GOOGLE_include_directive : enable
#include "post_common.glsl"
// The front element's surface, one simulation step per frame (src/env.h). inColor = last frame's state,
// R water depth, G film residue, B dust, A condensation. Runs at lens_sim_res; the result is next frame's input.
// Randomness is hashed from the cell and a time slot, so the same drop lands in the same place for every texel it
// covers, and nothing changes unless the simulation says so.
uint hh(uvec3 v) { v = v * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16u; v.x += v.y * v.z; return v.x; }
float h01(uvec3 v) { return float(hh(v)) * (1.0 / 4294967296.0); }

void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  vec2 sz = vec2(textureSize(inColor, 0)), uv = (vec2(p) + 0.5) / sz;
  if (u.env4.w > 0.5) { outC = vec4(0.0); return; }   // wiped / first frame
  float dt = u.env2.w, t = u.camPos.w, aspect = u.cam3.x / u.cam3.y;
  vec4 s = texelFetch(inColor, p, 0);
  // heavy water runs down the glass. The CPU accumulates the flow and hands over whole-texel steps (env2.xy), so the
  // water moves without being resampled (no blur that would depend on the frame rate); only the part of a drop
  // above the "sticking" depth moves.
  float h = s.r, film = s.g;
  ivec2 st = ivec2(u.env2.xy);
  if (st != ivec2(0)) {
    ivec2 q = p - st;
    vec4 up = (q.x < 0 || q.y < 0 || q.x >= int(sz.x) || q.y >= int(sz.y)) ? vec4(0.0) : texelFetch(inColor, q, 0);
    float mob0 = smoothstep(0.14, 0.35, s.r), mobU = smoothstep(0.14, 0.35, up.r);
    h = s.r * (1.0 - mob0) + up.r * mobU;
    film = max(s.g, up.r * mobU * 0.6);
  }
  // surface tension: wet neighbours pull together (drops merge), dry glass stays dry (rate per second)
  vec4 n = (texelFetch(inColor, clamp(p + ivec2(1, 0), ivec2(0), ivec2(sz) - 1), 0) + texelFetch(inColor, clamp(p - ivec2(1, 0), ivec2(0), ivec2(sz) - 1), 0) +
            texelFetch(inColor, clamp(p + ivec2(0, 1), ivec2(0), ivec2(sz) - 1), 0) + texelFetch(inColor, clamp(p - ivec2(0, 1), ivec2(0), ivec2(sz) - 1), 0)) * 0.25;
  if (h > 0.02 && n.r > 0.02) h = mix(h, n.r, 1.0 - exp(-dt * 5.0));
  // new drops: cells of ~3% of the height; each cell rolls the dice twice a second at its own phase
  const float CELL = 0.035;
  vec2 q = vec2(uv.x * aspect, uv.y) / CELL;
  ivec2 c0 = ivec2(floor(q));
  for (int j = -1; j <= 1; j++)
    for (int i = -1; i <= 1; i++) {
      ivec2 c = c0 + ivec2(i, j);
      uvec2 uc = uvec2(c + 4096);
      float ph = h01(uvec3(uc, 7u));
      float slotNow = floor(t * 2.0 + ph), slotPrev = floor((t - dt) * 2.0 + ph);
      if (slotNow == slotPrev) continue;
      uvec3 k = uvec3(uc, uint(slotNow) & 0xFFFFFu);
      if (h01(k) > u.env3.x) continue;
      vec2 ctr = vec2(c) + vec2(h01(k + 11u), h01(k + 23u));
      float r = mix(0.12, 0.5, pow(h01(k + 37u), 2.0));   // radius in cells
      float d = length(q - ctr) / r;
      if (d < 1.0) h += (0.12 + r * 0.5) * sqrt(1.0 - d * d);   // a dome of water
    }
  // condensation: edges cool first (and clear last); a little low-frequency variation
  float rr = length((uv - 0.5) * vec2(aspect, 1.0)) / (0.5 * aspect);
  float pat = (0.7 + 0.6 * rr * rr) * (0.7 + 0.6 * fbm(uv * vec2(aspect, 1.0) * 5.0));
  float cond = s.a + u.env3.z * dt * (u.env3.z > 0.0 ? pat : (2.0 - pat));
  cond *= exp(-dt * 50.0 * smoothstep(0.03, 0.12, h));      // water wipes fog away (per second, not per frame)
  if (cond > 0.85) h += (cond - 0.85) * dt * 0.05;          // heavy fog beads into tiny drops
  // dust: specks land one at a time; rain washes them off
  float dust = s.b;
  if (h01(uvec3(uvec2(p), uint(u.camFwd.w))) < u.env3.w * dt) dust = min(1.0, dust + 0.5 + 0.5 * h01(uvec3(uvec2(p), 99u)));
  dust *= 1.0 - smoothstep(0.04, 0.2, h) * min(dt * 2.0, 1.0);
  // drying
  h = max(h - u.env3.y * dt, 0.0);
  film = max(film - u.env3.y * dt * 0.15, 0.0);
  outC = vec4(min(h, 1.5), min(film, 1.0), dust, clamp(cond, 0.0, 1.0));
}
