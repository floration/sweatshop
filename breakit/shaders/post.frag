#version 460
#extension GL_GOOGLE_include_directive : enable
layout(set = 0, binding = 0) uniform sampler2D tA; layout(set = 0, binding = 1) uniform sampler2D tB;
layout(push_constant) uniform P { vec4 a, b; } p;   // a: mode, texel size, amount; b: exposure, time, flash, blur
layout(location = 0) in vec2 vUv; layout(location = 0) out vec4 oC;
float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
vec3 tonemap(vec3 c) {
  c = mat3(.59719, .07600, .02840, .35458, .90834, .13383, .04823, .01566, .83777) * c; vec3 a = c * (c + .0245786) - .000090537, b = c * (.983729 * c + .4329510) + .238081; c = a / b;
  c = mat3(1.60475, -.10208, -.00327, -.53108, 1.10813, -.07276, -.07367, -.00605, 1.07602) * c; return pow(clamp(c, 0., 1.), vec3(1. / 2.2));
}
vec3 S(vec2 o) { return min(texture(tA, vUv + o * p.a.yz).rgb, vec3(60.)); }
void main() {
  int m = int(p.a.x);
  if (m <= 1) { vec3 c = S(vec2(0.)) * .125; c += (S(vec2(-1, -1)) + S(vec2(1, -1)) + S(vec2(-1, 1)) + S(vec2(1, 1))) * .125; c += (S(vec2(-2, 0)) + S(vec2(2, 0)) + S(vec2(0, -2)) + S(vec2(0, 2))) * .0625; c += (S(vec2(-2, -2)) + S(vec2(2, -2)) + S(vec2(-2, 2)) + S(vec2(2, 2))) * .03125; if (m == 0) { float l = max(c.r, max(c.g, c.b)); c *= l / (l + 1.2); c = min(c, vec3(24.)); } oC = vec4(c, 1.); return; }
  if (m == 2) { vec3 c = S(vec2(0.)) * 4. + (S(vec2(-1, 0)) + S(vec2(1, 0)) + S(vec2(0, -1)) + S(vec2(0, 1))) * 2. + S(vec2(-1, -1)) + S(vec2(1, -1)) + S(vec2(-1, 1)) + S(vec2(1, 1)); oC = vec4(c / 16. * p.a.w, 0.); return; }
  vec2 q = vUv - .5; float ca = dot(q, q) * .0025 + p.b.w * .010; vec2 e = p.a.yz; vec3 c = vec3(texture(tA, vUv + q * ca).r, texture(tA, vUv).g, texture(tA, vUv - q * ca).b);
  vec3 nb = (min(texture(tA, vUv + vec2(e.x, 0.)).rgb, 30.) + min(texture(tA, vUv - vec2(e.x, 0.)).rgb, 30.) + min(texture(tA, vUv + vec2(0., e.y)).rgb, 30.) + min(texture(tA, vUv - vec2(0., e.y)).rgb, 30.)) * .25; vec3 c0 = min(c, vec3(30.)); c = max(c + (c0 - nb) * .22 / (1. + c0), vec3(0.));
  if (p.b.w > .01) { vec3 s = vec3(0.); for (int i = 0; i < 8; i++) s += texture(tA, vUv - q * (float(i) + hash(gl_FragCoord.xy)) / 8. * p.b.w * .10).rgb; c = mix(c, s / 8., clamp(p.b.w * 1.5, 0., .85)); }
  c = mix(c, texture(tB, vUv).rgb, .045); c *= p.b.x * (1. - dot(q, q) * .55); c += p.b.z * vec3(1., .85, .6);
  c = tonemap(c); float l = dot(c, vec3(.3, .6, .1)); c = mix(vec3(l), c, 1.06); c += (hash(gl_FragCoord.xy + fract(p.b.y) * 911.) - .5) * mix(.026, .010, l); oC = vec4(c, 1.);
}
