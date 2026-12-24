#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "tex.glsl"
#include "look.glsl"
// scene.frag - the box: backdrop, colored shadows, the stuff, the things
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
float walls(vec2 p) { p = clamp(p, vec2(0.0), vec2(GW - 1.01, GH - 1.01)); ivec2 c = ivec2(p); vec2 f = p - vec2(c); int i = c.y * GW + c.x; return mix(mix(wal[i], wal[i + 1], f.x), mix(wal[i + GW], wal[i + GW + 1], f.x), f.y); }
float solids(vec2 p, out int id) { float d = walls(p); id = -1; for (int k = 0; k < U.cnt.y; k++) { vec2 q = p - U.things[k * 3].xy; float s = U.things[k * 3 + 1].w; if (dot(q, q) > 3200.0 * s * s) continue; float t = thing(k, p, 0.0); if (t < d) { d = t; id = k; } } return d; }
vec3 paper(vec2 p) {
  int b = int(U.res.w); vec2 q = p / vec2(GW, GH); vec3 a, c; if (b == 0) { a = vec3(0.93, 0.87, 0.80); c = vec3(0.76, 0.66, 0.60); } else if (b == 1) { a = vec3(0.66, 0.84, 0.86); c = vec3(0.45, 0.60, 0.74); } else if (b == 2) { a = vec3(0.93, 0.72, 0.78); c = vec3(0.70, 0.52, 0.74); } else { a = vec3(0.17, 0.16, 0.22); c = vec3(0.045, 0.045, 0.075); }
  vec3 k = lin(mix(c, a, smoothstep(-0.1, 1.0, q.y))) * (1.0 + 0.22 * exp(-3.5 * dot(q - vec2(0.33, 0.72), q - vec2(0.33, 0.72)))); k *= 1.0 - 0.45 * smoothstep(0.10, 0.0, q.y) * 0.6; return k;
}
void main() {
  vec2 px = uv * U.res.xy, p = (px - U.view.xy) / U.view.zw * vec2(GW, GH); p.y = float(GH) - p.y; float cell = U.view.z / float(GW), aa = 0.7 / cell;
  vec2 hb = vec2(GW, GH) * 0.5; float bd = rbox(p - hb, hb - 1.0, 5.0); vec3 page = lin(U.res.w > 2.5 ? vec3(0.13, 0.125, 0.165) : vec3(0.955, 0.93, 0.90));
  if (bd > 6.0) { float s = exp(-max(bd - 1.0, 0.0) * 0.12); o = vec4(page * (1.0 - 0.10 * s), 1.0); return; }
  vec2 u = wuv(p); int id; vec2 so = vec2(2.6, -4.2); float dark = U.res.w > 2.5 ? 0.6 : 1.0;
  // shadow on the backdrop: clear stuff lets its color through
  vec4 s1 = bic(BL, wuv(p - so), 2.0), s2 = bic(BL, wuv(p - so * 2.6), 4.0); vec3 sh = vec3(1.0); sh *= 1.0 - 0.42 * s1.a + 0.38 * s1.rgb; sh *= 1.0 - 0.30 * s2.a + 0.22 * s2.rgb;
  float ds = solids(p - so, id); sh *= 1.0 - 0.34 * smoothstep(3.0, -2.0, ds); vec3 bg = paper(p); vec3 c = bg * sh;

  // the stuff
  vec4 h = bic(HT, u, 0.0); float cov = h.y;
  if (cov > 0.004) {
    vec4 f0 = bic(F0, u, 0.0), f1 = bic(F1, u, 0.0), f2 = bic(F2, u, 0.0); float w = max(f0.a, 1e-4); vec3 K = f0.rgb / w; vec4 L = vec4(f1.xyz / w, f2.y / w); float temp = f1.w / w, grain = f2.z / w, thk = f2.w / w;
    float e = mix(0.95, 0.45, grain); vec2 g = vec2(bic(HT, wuv(p + vec2(e, 0.0)), 0.0).x - bic(HT, wuv(p - vec2(e, 0.0)), 0.0).x, bic(HT, wuv(p + vec2(0.0, e)), 0.0).x - bic(HT, wuv(p - vec2(0.0, e)), 0.0).x) / (2.0 * e);
    g *= mix(1.0, 0.45, grain); vec3 n = normalize(vec3(-g * 0.95, 1.0)); float mean = bic(BL, u, 3.0).a, ao = clamp(0.55 + 0.045 * h.x + 0.35 * (1.0 - mean), 0.35, 1.0);
    vec2 rp = p + n.xy * (2.0 + 0.9 * h.z) ; vec3 th = paper(rp); vec4 rs = bic(BL, wuv(rp - so), 3.0); th *= 1.0 - 0.25 * rs.a + 0.45 * rs.rgb; th *= 1.0 + 0.55 * smoothstep(0.1, 0.9, n.y * -0.7 + n.x * 0.5);
    vec3 m = shade(n, K, L, thk * (0.25 + 0.16 * h.x), h.w, temp, th, ao); m *= 1.0 - 0.22 * smoothstep(2.5, 0.0, solids(p, id)); c = mix(c, m, smoothstep(0.02, 0.75, cov));
  }
  // things
  float d = solids(p, id), ed = smoothstep(aa, -aa, d);
  if (ed > 0.0) {
    int a1, a2; float e = 0.5; vec2 g = vec2(solids(p + vec2(e, 0.0), a1) - solids(p - vec2(e, 0.0), a2), solids(p + vec2(0.0, e), a1) - solids(p - vec2(0.0, e), a2)); float gl = length(g); g = gl > 1e-4 ? g / gl : vec2(0.0); int t = id < 0 ? -1 : int(U.things[id * 3].w);
    float R = t == 5 ? 7.0 : t == 1 ? 12.0 : t == 9 ? 6.0 : 2.4; if (id >= 0) R *= U.things[id * 3 + 1].w; float k = clamp(1.0 + d / R, 0.0, 1.0); vec3 n = normalize(vec3(g * k * k * 0.95, sqrt(max(1.0 - 0.9 * k * k * k * k, 0.02)))); vec3 col = vec3(0.90, 0.88, 0.86); vec4 L = vec4(0.0, 0.25, 1.0, 0.0); float glow = 0.0;
    vec2 q = id < 0 ? p : toLocal(id, p, 0.0);
    if (t == 0) col = vec3(0.93, 0.62, 0.55); if (t == 1) { col = vec3(0.86, 0.24, 0.26); L.y = 0.08; } if (t == 2) { col = vec3(0.80, 0.62, 0.42) * (0.93 + 0.07 * sin(q.y * 3.2 + 1.2 * sin(q.x * 0.21) + 3.0)); L.y = 0.55; }
    if (t == 3 || t == 4 || t == 6) { col = vec3(0.93, 0.98, 0.985); L = vec4(0.0, 0.02, 0.0, 0.0); } if (t == 7) col = vec3(0.95, 0.93, 0.88); if (t == 8 || t == 10 || t == 12) { col = vec3(0.86, 0.87, 0.90); L = vec4(1.0, 0.09, 1.0, 0.0); }
    if (t == 5) { col = vec3(0.98, 0.80, 0.10); L.y = 0.10; if (q.x > 14.2 && q.y < 11.8 && q.y > 5.0) col = vec3(0.95, 0.42, 0.08); if (length(q - vec2(10.5, 12.0)) < 1.5) { col = vec3(0.03); L.y = 0.02; } }
    if (t == 9) { col = vec3(0.98, 0.74, 0.30); L = vec4(1.0, 0.22, 1.0, 0.0); } if (t == 11) { col = q.x > 0.0 ? vec3(0.84, 0.13, 0.14) : vec3(0.16, 0.30, 0.78); if (abs(q.x) > 9.4) { col = vec3(0.80); L = vec4(1.0, 0.2, 1.0, 0.0); } } if (t == 13) { col = vec3(0.16); L.y = 0.4; glow = smoothstep(-1.5, 2.4, q.y); }
    vec3 m = shade(n, -log(lin(col)), L, 1.6, 0.5, 0.0, L.z < 0.5 ? mix(paper(p + n.xy * 6.0), c, 0.25) * 1.16 + 0.05 : bg, 0.95) + heat(0.75) * glow * 0.9; c = mix(c, m, ed);
  }
  // the hand, the magnet and the other tools
  int tk = int(U.tool.w); if (tk > 0 && tk != 3) { float r = length(p - U.tool.xy); if (tk == 5 || tk == 6) { float m = smoothstep(aa, -aa, r - 5.0); vec2 q = (p - U.tool.xy) / 5.0; vec3 n = vec3(q, sqrt(max(0.05, 1.0 - dot(q, q)))); vec3 mc = tk == 5 ? vec3(0.85, 0.12, 0.13) : vec3(0.15, 0.32, 0.82); c = mix(c, shade(normalize(n), -log(lin(mc)), vec4(0.0, 0.08, 1.0, 0.0), 1.0, 0.5, 0.0, bg, 1.0), m); } }
  // the pane of glass in front
  c = mix(c, c * 1.02 + 0.003, smoothstep(0.02, 0.0, abs(fract((p.x + p.y * 0.55) / 380.0 + 0.12) - 0.5) - 0.045)); float rim = smoothstep(-2.4, -0.4, bd); vec2 rn = normalize(p - hb); c = mix(c, page * (0.92 + 0.25 * dot(rn, vec2(-0.5, 0.8))), rim * 0.85); c = mix(c, page * (1.0 - 0.10 * exp(-max(bd - 1.0, 0.0) * 0.12)), smoothstep(0.6, 1.2, bd));
  o = vec4(c, 1.0);
}
