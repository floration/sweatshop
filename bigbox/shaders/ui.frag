#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "tex.glsl"
#include "look.glsl"
#include "grain.glsl"
// ui.frag - b.x says what the quad is: 0 rounded rect, 1 letter, 2 ball of a material, 3 tool picture, 4 thing picture, 5 ring
layout(location = 0) in vec2 q; layout(location = 1) flat in int id; layout(location = 0) out vec4 o;
float arcd(vec2 p, float r, float a0, float a1) { float a = atan(p.y, p.x); a = clamp(a, a0, a1); return length(p - r * vec2(cos(a), sin(a))); }
float icon(int k, vec2 p) { // -1..1, y up
  if (k == 0) return min(length(p - vec2(0.0, -0.25)) - 0.48, max(abs(p.x) * 0.86 + (p.y - 0.82) * 0.5, -p.y - 0.02));          // drop
  if (k == 1) return min(rbox(p - vec2(0.0, 0.22), vec2(0.42), 0.12), min(seg(p, vec2(-0.45, -0.78), vec2(0.45, -0.78), 0.08), seg(p, vec2(0.0, -0.32), vec2(0.0, -0.5), 0.08))); // drop a shape
  if (k == 2) { float d = rbox(p - vec2(0.02, -0.38), vec2(0.42, 0.36), 0.22); for (int i = 0; i < 4; i++) { float x = -0.30 + 0.213 * float(i); d = min(d, seg(p, vec2(x, -0.3), vec2(x, 0.42 + 0.13 * float(i == 1 || i == 2)), 0.095)); } return min(d, seg(p, vec2(-0.34, -0.45), vec2(-0.68, -0.02), 0.10)); } // hand
  if (k == 3) return min(seg(p, vec2(-0.1, 0.8), vec2(-0.1, -0.2), 0.2), abs(length((p - vec2(-0.1, -0.62)) * vec2(0.55, 1.4)) - 0.30) - 0.07);       // finger
  if (k == 4) { float d = abs(length(p - vec2(0.0, 0.1)) - 0.5) - 0.17; d = p.y < 0.1 ? min(1e9, abs(abs(p.x) - 0.5) - 0.17) : d; return max(max(d, -p.y - 0.75), -(abs(p.y + 0.42) - 0.05)); }                    // magnet
  if (k == 5) { float d = seg(p, vec2(-0.75, 0.0), vec2(0.7, 0.0), 0.08); d = min(d, seg(p, vec2(-0.55, 0.4), vec2(0.35, 0.4), 0.08)); d = min(d, seg(p, vec2(-0.55, -0.4), vec2(0.35, -0.4), 0.08)); d = min(d, arcd(p - vec2(0.35, 0.58), 0.18, -1.57, 2.2) - 0.08); return min(d, arcd(p - vec2(0.35, -0.58), 0.18, -2.2, 1.57) - 0.08); } // wind
  if (k == 6) { float d = max(length(p - vec2(0.22, -0.18)) - 0.62, length(p - vec2(-0.22, -0.18)) - 0.62); d = smin(d, seg(p, vec2(0.0, 0.0), vec2(0.12, 0.72), 0.06), 0.3); d = smin(d, length(p - vec2(0.0, -0.38)) - 0.40, 0.2); return max(d, -(length(p - vec2(0.0, -0.45)) - 0.17)); } // flame
  if (k == 7) { float d = 9.0; for (int i = 0; i < 3; i++) { float a = 1.0472 * float(i) + 0.5236; vec2 e = vec2(cos(a), sin(a)), f = vec2(dot(p, e), dot(p, vec2(-e.y, e.x))); f = abs(f); d = min(d, min(seg(f, vec2(0.0), vec2(0.76, 0.0), 0.065), seg(f, vec2(0.45, 0.0), vec2(0.66, 0.2), 0.06))); } return d; } // snowflake
  if (k == 8) return min(seg(p, vec2(-0.7, -0.5), vec2(-0.1, -0.1), 0.17), seg(p, vec2(-0.1, -0.1), vec2(0.7, 0.45), 0.17));      // wall
  if (k == 9) { vec2 r = vec2(p.x * 0.8 + p.y * 0.6, -p.x * 0.6 + p.y * 0.8); return max(rbox(r, vec2(0.75, 0.36), 0.12), -(abs(r.x + 0.12) - 0.05)); } // eraser
  return length(p) - 0.5;
}
void main() {
  Q u = uq[id]; vec2 sz = u.rect.zw, p = (q - 0.5) * sz; int t = int(u.b.x); vec4 c = u.col;
  if (t == 0) { float r = u.b.y, soft = max(u.b.z, 0.75), d = rbox(p, sz * 0.5 - (u.b.z > 0.0 ? u.b.z : 0.0), r); c.a *= smoothstep(soft, -soft, d); if (u.b.w > 0.0) { c.rgb *= 1.0 + u.b.w * (0.10 * smoothstep(-0.5, 0.5, -p.y / sz.y) - 0.05); c.rgb += u.b.w * 0.16 * smoothstep(1.6, 0.0, abs(d + 2.2)) * smoothstep(0.15, -0.5, p.y / sz.y); } }
  else if (t == 1) { float d = texture(FT, mix(u.a.xy, u.a.zw, q)).r, w = clamp(fwidth(d), 0.01, 0.3); c.a *= smoothstep(0.5 - w * 0.8, 0.5 + w * 0.8, d); }
  else if (t == 2) { vec2 s = p / (sz.x * 0.5) * vec2(1.0, -1.0); float a = atan(s.y, s.x), l = length(s) * 1.10, rr = 0.94 + 0.05 * sin(a * 3.0 + u.b.z * 2.1 + U.grav.w * 0.9) + 0.03 * sin(a * 2.0 - U.grav.w * 0.7 + u.b.z); float e = l / rr; if (e > 1.12) discard; uint m = uint(u.b.y); vec4 L = ML(m), M = MM(m);
    float zz = 0.5 + 0.5 * sin(s.x * 3.0 + 2.0 * sin(s.y * 2.6 + u.b.z)) * M.w * 0.5; vec2 k = s / rr; float r2 = min(dot(k, k) * 1.2, 0.995); vec3 n = normalize(vec3(k * 1.05 + 0.10 * M.w * vec2(cos(s.x * 5.0 + s.y * 3.0), sin(s.y * 6.0)), sqrt(1.0 - r2))); float tmp = m == 13u ? 0.55 + 0.45 * zz : 0.0; vec3 bg = lin(vec3(0.93, 0.90, 0.87));
    vec3 col = shade(n, m == 13u ? mix(vec3(2.9), u.a.rgb, 0.8) : u.a.rgb, L, M.z * 1.6, zz, tmp, bg, 0.95); if (MG(m).x > 0.0) { // a handful of big grains
      vec2 w = s * 1.9 + 7.3; const vec2 H = vec2(1.0, 1.732); vec2 g1 = mod(w, H) - H * 0.5, g2 = mod(w - H * 0.5, H) - H * 0.5, gv = dot(g1, g1) < dot(g2, g2) ? g1 : g2, ci = floor((w - gv) * 2.0 + 0.5); float h = h1(ci.x * 3.1 + ci.y * 17.0 + 1.0); vec3 K = u.a.rgb; if (u.b.w > 0.0) { vec3 pal = clamp(0.5 + 0.62 * cos(6.28318 * (h * 3.0 + vec3(0.0, 0.33, 0.67))), 0.03, 0.97); K = -log(lin(pal)); }
      int k = int(M.x); float an = k == 11 ? (h - 0.5) * 2.0 : h * 6.28; vec2 lq = gv / (k == 8 ? 0.60 : 0.53); lq = vec2(cos(an) * lq.x + sin(an) * lq.y, -sin(an) * lq.x + cos(an) * lq.y); if (k == 8) lq.y *= 2.8; vec4 gc = grainLook(k, lq, an, h, K, L, m == COAL ? 0.45 * h : 0.0, h * 1.2); col = mix(exp(-K) * 0.30 + 0.05, gc.rgb, gc.a) * (0.72 + 0.34 * n.y + 0.1); }
    else if (M.x > 0.0) { vec2 g = floor(s * 13.0); float h = h1(g.x + g.y * 57.0 + 3.0); vec3 b = exp(-u.a.rgb); if (M.x == 5.0 || M.x == 14.0) col = b * (0.88 + 0.16 * h) * (0.86 + 0.28 * n.y) + (M.x == 14.0 ? 0.5 * step(0.93, h) : 0.0); else if (M.x == 6.0) col = b * (0.55 + 0.35 * sin(h * 50.0 + U.grav.w * 2.0) + 0.35 * n.z) + 0.25 * step(0.9, h); else if (M.x == 1.0) col = b * (0.65 + 0.7 * h) * (0.5 + 0.6 * n.y * 0.6 + 0.35); else if (M.x == 2.0) { float f = pow(0.5 + 0.5 * sin(h * 60.0 + U.grav.w * 1.5), 8.0); col = b * (0.35 + 0.8 * h) * (0.6 + 0.5 * n.y) + f * (0.4 + rainbow(h)) * 1.2; } else { float f = abs(fract((s.x * 0.6 + s.y) * 7.0 + 0.25 * sin(s.x * 9.0)) - 0.5); col = mix(vec3(0.03), vec3(0.42), f * (0.5 + 0.7 * n.y)); } }
    c = vec4(pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2)), u.col.a * smoothstep(1.03, 0.96, e)); }
  else if (t == 3) { float s = sz.x * 0.5, d = icon(int(u.b.y), p / s * vec2(1.0, -1.0)) * s; c.a *= smoothstep(0.8, -0.8, d); }
  else if (t == 4) { int k = int(u.b.y); float s = u.b.z; vec2 l = p * vec2(1.0, -1.0) / s; if (k == 4) l.y -= 2.0; float d = shape(k, l) * s; if (k == 11) c.rgb = l.x > 0.0 ? vec3(0.82, 0.22, 0.22) : vec3(0.24, 0.38, 0.80); c.a *= smoothstep(0.8, -0.8, d); }
  else { float d = abs(length(p) - (sz.x * 0.5 - 2.0 - u.b.y)) - u.b.y; c.a *= smoothstep(0.8, -0.8, d); }
  o = c;
}
