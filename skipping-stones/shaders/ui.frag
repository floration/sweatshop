#version 460
layout(location = 0) in vec2 vP; layout(location = 1) flat in vec4 vA; layout(location = 2) flat in vec4 vB; layout(location = 3) in vec4 vC; layout(location = 0) out vec4 oC;
float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float vn(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
// vB.x: 0 rounded box (A: center, half size; B.y radius, B.z outline), 1 stroke (A: ends; B.y half width, B.z how much pencil), 2 paper (A: center, half size)
void main() {
  int k = int(vB.x + .5); float a = 1.; vec3 c = vC.rgb;
  if (k == 1) { vec2 e = vA.zw - vA.xy; float t = clamp(dot(vP - vA.xy, e) / max(dot(e, e), 1e-6), 0., 1.), d = length(vP - vA.xy - e * t) - vB.y; a = clamp(.5 - d, 0., 1.); if (vB.z > 0.) a *= mix(1., smoothstep(.12, .62, vn(vP * .9) * .6 + vn(vP * 2.3 + 7.) * .4 + .22), vB.z); }
  else { vec2 q = abs(vP - vA.xy) - vA.zw + vB.y; float d = length(max(q, 0.)) + min(max(q.x, q.y), 0.) - vB.y; if (vB.z > 0.) d = abs(d + vB.z * .5) - vB.z * .5; a = clamp(.5 - d, 0., 1.); if (k == 2) { float n = vn(vP * .5) * .4 + vn(vP * 1.7) * .3 + vn(vP * .012) * .9; c *= .93 + .09 * n; c *= 1. - .10 * smoothstep(-60., 0., d); } }
  a *= vC.a; oC = vec4(c * a, a);
}
