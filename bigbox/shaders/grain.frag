#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "tex.glsl"
#include "look.glsl"
#include "grain.glsl"
layout(location = 0) in vec2 q; layout(location = 1) flat in vec4 k; layout(location = 2) flat in vec4 s; layout(location = 3) flat in vec4 L; layout(location = 0) out vec4 o;
void main() {
  vec3 c = exp(-k.rgb); int g = int(s.y); float r2 = dot(q, q);
  if (g == 1) { if (r2 > 1.0) discard; float a = k.w, l = dot(vec2(cos(a) * q.x - sin(a) * q.y, sin(a) * q.x + cos(a) * q.y), vec2(-0.5, 0.75)); c *= (0.62 + 0.75 * s.x) * (0.78 + 0.42 * l); if (s.x > 0.97) c += min(0.7, 0.06 + 1.6 * max(c.r, max(c.g, c.b))); o = vec4(c, smoothstep(1.0, 0.6, r2)); return; }
  if (g == 2) { // a flake: a little hexagon mirror that turns with the flow
    vec2 h = abs(q); float d = max(h.x * 0.866 + h.y * 0.5, h.y); if (d > 0.86) discard; float t = k.w * 1.7 + s.x * 63.0; vec3 n = normalize(vec3(sin(t) * 0.75, cos(t * 1.31 + s.x * 9.0) * 0.75, 1.0)); vec3 r = reflect(vec3(0.0, 0.0, -1.0), n), e = env(r, 0.02); vec3 ir = mix(vec3(1.0), 0.5 + 1.0 * rainbow(s.x * 0.35 + n.x * 0.6 + n.y * 0.4), 0.45);
    c = c * ir * (0.22 + e * 1.0) + pow(max(dot(n, normalize(vec3(-0.30, 0.42, 1.0))), 0.0), 220.0) * 9.0 * ir; o = vec4(c, 0.96); return; }
  if (g == 3) { float d = abs(q.x) > 0.8 ? length(vec2((abs(q.x) - 0.8) * 5.0, q.y)) : abs(q.y); if (d > 1.0) discard; float a = k.w; vec3 n = normalize(vec3(-sin(a) * q.y, cos(a) * q.y, 0.7)); o = vec4(env(reflect(vec3(0.0, 0.0, -1.0), n), 0.25) * vec3(0.30, 0.31, 0.34) * (0.6 + 0.8 * s.x), 1.0); return; }
  if (r2 > 1.0 && g != 9 && g != 8) discard;
  if (g == 99) { o = vec4(0.10, 0.05, 0.05, 0.15 * smoothstep(1.0, 0.2, r2)); return; }
  if (g == 5) { c *= 0.80 + 0.28 * s.x; o = vec4(c, smoothstep(1.0, 0.4, r2) * 0.8 * (1.0 - s.w)); return; }                                           // fine powder
  if (g == 14) { c *= 0.76 + 0.36 * s.x; float t = k.w * 2.0 + s.x * 97.0, f = pow(max(sin(t), 0.0), 24.0) * step(0.82, fract(s.x * 13.0)); o = vec4(c + f * 1.6, smoothstep(1.0, 0.5, r2) * 0.9); return; } // crystals
  if (g == 6) { float e = 0.55 + 0.012 * min(s.w, 160.0) + 0.25 * sin(U.grav.w * 2.0 + s.x * 40.0), f = (1.0 - r2) * (1.0 - r2); c = pow(c, vec3(1.25)); o = vec4(mix(c, vec3(1.0), 0.10 * f * f) * (0.35 + 1.0 * e), clamp(f * 1.1, 0.0, 1.0)); return; } // glowing dust
  if (g == 13) { float t = clamp(s.z, 0.0, 1.0), f = (1.0 - r2) * (1.0 - r2), hot = smoothstep(0.35, 0.75, t); vec3 fc = mix(vec3(1.1, 0.09, 0.0), vec3(1.85, 0.95, 0.10), smoothstep(0.5, 1.0, t)); o = vec4(mix(vec3(0.10, 0.09, 0.09), fc, hot), f * mix(0.10 * smoothstep(0.1, 0.3, t), 0.65, hot)); return; } // fire, then smoke
  o = grainLook(g, q, k.w, s.x, k.rgb, L, s.z, s.w); if (o.a < 0.01) discard;
  // sunk into something: clear stuff tints it, thick stuff covers some of it
  vec2 p = (gl_FragCoord.xy - U.view.xy) / U.view.zw; vec4 f0 = bic(F0, p, 0.0); float cov = smoothstep(0.12, 0.6, f0.a);
  if (cov > 0.01) { vec4 f1 = bic(F1, p, 0.0); vec3 K = f0.rgb / f0.a; float op = clamp(f1.z / f0.a, 0.0, 1.0); o.rgb *= mix(vec3(1.0), exp(-K * 0.7), cov * (1.0 - op)); o.a *= 1.0 - cov * op * 0.8 * smoothstep(0.25, 0.75, fract(s.x * 7.31)); }
}
