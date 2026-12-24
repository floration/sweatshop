#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "look.glsl"
layout(location = 0) in vec2 q; layout(location = 1) flat in vec4 k; layout(location = 2) flat in vec4 s; layout(location = 0) out vec4 o;
void main() {
  vec3 c = exp(-k.rgb); int g = int(s.y);
  if (g == 1) { float r = dot(q, q); if (r > 1.0) discard; float a = k.w, l = dot(vec2(cos(a) * q.x - sin(a) * q.y, sin(a) * q.x + cos(a) * q.y), vec2(-0.5, 0.75)); c *= (0.62 + 0.75 * s.x) * (0.78 + 0.42 * l); if (s.x > 0.97) c += 0.7; o = vec4(c, smoothstep(1.0, 0.6, r)); return; }
  if (g == 2) { // a flake: a little hexagon mirror that turns with the flow
    vec2 h = abs(q); float d = max(h.x * 0.866 + h.y * 0.5, h.y); if (d > 0.86) discard; float t = k.w * 1.7 + s.x * 63.0; vec3 n = normalize(vec3(sin(t) * 0.75, cos(t * 1.31 + s.x * 9.0) * 0.75, 1.0)); vec3 r = reflect(vec3(0.0, 0.0, -1.0), n), e = env(r, 0.02); vec3 ir = mix(vec3(1.0), 0.5 + 1.0 * rainbow(s.x * 0.35 + n.x * 0.6 + n.y * 0.4), 0.45);
    c = c * ir * (0.22 + e * 1.0) + pow(max(dot(n, normalize(vec3(-0.30, 0.42, 1.0))), 0.0), 220.0) * 9.0 * ir; o = vec4(c, 0.96); return; }
  float d = abs(q.x) > 0.8 ? length(vec2((abs(q.x) - 0.8) * 5.0, q.y)) : abs(q.y); if (d > 1.0) discard; float a = k.w; vec3 n = normalize(vec3(-sin(a) * q.y, cos(a) * q.y, 0.7)); o = vec4(env(reflect(vec3(0.0, 0.0, -1.0), n), 0.25) * vec3(0.30, 0.31, 0.34) * (0.6 + 0.8 * s.x), 1.0);
}
