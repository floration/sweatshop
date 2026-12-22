#version 460
layout(set = 0, binding = 0) uniform sampler2DArray tIcon;
layout(location = 0) in vec2 vP; layout(location = 1) flat in vec4 vA; layout(location = 2) flat in vec4 vB; layout(location = 3) in vec4 vC; layout(location = 0) out vec4 oC;
float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float vn(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
vec3 tonemap(vec3 c) { c = mat3(.59719, .07600, .02840, .35458, .90834, .13383, .04823, .01566, .83777) * c; vec3 a = c * (c + .0245786) - .000090537, b = c * (.983729 * c + .4329510) + .238081; c = a / b; c = mat3(1.60475, -.10208, -.00327, -.53108, 1.10813, -.07276, -.07367, -.00605, 1.07602) * c; return pow(clamp(c, 0., 1.), vec3(1. / 2.2)); }
// vB.x: 0 rounded box (A: centre, half size; B.y radius, B.z outline), 1 stroke (A: ends; B.y half width, B.z worn paint), 2 icon (A: rect; B.y layer)
void main() {
  int k = int(vB.x + .5); float a = 1.; vec3 c = vC.rgb;
  if (k == 0) { vec2 q = abs(vP - vA.xy) - vA.zw + vB.y; float d = length(max(q, 0.)) + min(max(q.x, q.y), 0.) - vB.y; if (vB.z > 0.) d = abs(d + vB.z * .5) - vB.z * .5; a = clamp(.5 - d, 0., 1.); }
  else if (k == 1) { vec2 e = vA.zw - vA.xy; float l = max(length(e), 1e-4); vec2 u = e / l, q = vP - (vA.xy + vA.zw) * .5; vec2 d2 = abs(vec2(dot(q, u), dot(q, vec2(-u.y, u.x)))) - vec2(l * .5 + vB.y * .92, vB.y); float d = max(d2.x, d2.y); a = clamp(.5 - d, 0., 1.); if (vB.z > 0.) { float n = vn(vP * .55) * .5 + vn(vP * .16 + 7.) * .5; a *= mix(1., smoothstep(.24, .46, n + .10), vB.z); } }
  else { vec2 uv = (vP - vA.xy) / vA.zw; vec4 t = texture(tIcon, vec3(uv, vB.y)); c = tonemap(t.rgb) * vC.rgb; a = clamp(t.a, 0., 1.); }
  a *= vC.a; oC = vec4(c * a, a);
}
