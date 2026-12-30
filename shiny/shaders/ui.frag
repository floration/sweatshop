#version 460
#extension GL_GOOGLE_include_directive : require
#include "noise2.glsl"
layout(push_constant) uniform P { vec4 res; vec4 vein; } k;   // res: width, height, pixels per virtual unit. vein: the theme's line color, w: 1 for a dark theme
layout(std430, set = 0, binding = 0) readonly buffer Letters { uint ink[]; }; layout(set = 0, binding = 1) uniform sampler2D scene;
layout(location = 0) flat in vec4 vA; layout(location = 1) flat in vec4 vB; layout(location = 2) in vec4 vC; layout(location = 0) out vec4 o;
// vB = (radius, thickness, kind, extra). 0 flat triangle, 1 capsule from A.xy to A.zw, 2 rounded box at A.xy half size A.zw, 3 its outline, 4 soft glow,
// 5 a letter: A = left, top, where its pixels begin, their width, B.x their height. 6 a soft shadow, 7 a shadow inside the box (extra: how it is shifted), 8 marble, 9 brushed brass,
// 10 padded velvet, 11 travertine, 12 a box with stepped corners, 13 its outline, 14 a pearl (extra: lit), 15 a star with four points, 16 frosted glass, 17 a satin ribbon
float box(vec2 p, float r) { vec2 q = abs(p - vA.xy) - vA.zw + r; return length(max(q, 0.)) + min(max(q.x, q.y), 0.) - r; }
float steps(vec2 p, float s) { vec2 q = abs(p - vA.xy) - vA.zw; return min(max(q.x, q.y + 2. * s), min(max(q.x, q.y) + s, max(q.x + 2. * s, q.y))); }
vec3 tone(vec3 c, vec2 uv) { vec2 q = uv - .5; c *= (1. - dot(q, q) * .85) * 1.05; c = (c * (2.51 * c + .03)) / (c * (2.43 * c + .59) + .14); return pow(clamp(c, 0., 1.), vec3(1. / 2.2)) * vec3(1.012, 1., .982); }
void main() {
    vec2 p = gl_FragCoord.xy, e = p - vA.xy; vec3 c = vC.rgb; float a = 1., s = k.res.z, op = vC.a; int K = int(vB.z + .5); bool dark = k.vein.w > .5;
    if (K == 1) { vec2 d = vA.zw - vA.xy, q = p - vA.xy; float h = clamp(dot(q, d) / max(dot(d, d), 1e-5), 0., 1.); a = clamp(vB.x + .5 - length(q - d * h), 0., 1.); }
    else if (K == 2) a = clamp(.5 - box(p, vB.x), 0., 1.);
    else if (K == 3) a = clamp(.5 - (abs(box(p, vB.x) + vB.y * .5) - vB.y * .5), 0., 1.);
    else if (K == 4) { float d = length(e / vA.zw); a = clamp(1. - d, 0., 1.); a *= a; }
    else if (K == 5) { ivec2 q = ivec2(floor(e)); if (q.x < 0 || q.y < 0 || q.x >= int(vA.w) || q.y >= int(vB.x)) discard; uint i = uint(vA.z) + uint(q.y) * uint(vA.w) + uint(q.x); a = float((ink[i >> 2] >> ((i & 3u) * 8u)) & 255u) / 255.; if (vB.y < .99) a = pow(a, vB.y); }
    else if (K == 6) a = 1. - smoothstep(-vB.y, vB.y, box(p, vB.x));
    else if (K == 7) { vec2 d = vec2(mod(vB.w, 256.), floor(vB.w / 256.)) / 4. - 32.; a = clamp(.5 - box(p, vB.x), 0., 1.) * smoothstep(-vB.y, vB.y * .4, box(p - d, vB.x)); }
    else if (K == 8) { a = clamp(.5 - box(p, vB.x), 0., 1.); vec2 q = p / (300. * s) + vec2(vB.w, 0); float v = veins(q, 44.) * .60, m = fb2(q * 2., 4); c = mix(mix(c, vec3(0), dark ? .25 * (1. - m) : .06 * (1. - m)), k.vein.rgb, v * (dark ? .50 : .55)); c = mix(c, vec3(1), (dark ? .10 : .8) * clamp(2. * s - e.y - vA.w, 0., 1.)); }
    else if (K == 9) { a = clamp(.5 - box(p, vB.x), 0., 1.); float t = clamp((e.y / vA.w + 1.) * .5, 0., 1.), l = .72 + .55 * sin(min(t * 1.05, 1.) * 2.7 + .35) + .10 * (n2(p / s * vec2(.03, 2.2)) - .5); c = c * l + vec3(.05, .035, 0); }
    else if (K == 10) { float d = box(p, vB.x); a = clamp(.5 - d, 0., 1.); float g = smoothstep(-34. * s, 0., d); vec2 n = e / vA.zw; float l = 1. + .06 * (n2(p / s * .9) - .5) + g * (-.385 * n.y - .20 * n.x) * (dark ? 1.1 : .35) - (dark ? .10 : .02) * n.y; c = mix(c * l, dark ? vec3(.773, .416, .486) : vec3(1), g * .22 * clamp(.2 - n.y, 0., 1.)); }
    else if (K == 11) { a = clamp(.5 - box(p, vB.x), 0., 1.); vec2 q = p / s; float f = fb2(vec2(q.x / 420., q.y / 46. + fb2(q / vec2(260, 200), 3) * 2.), 5); c *= .90 + .20 * f - (n2(q / vec2(11, 3.4)) > .90 ? .05 : 0.); }
    else if (K == 12) a = clamp(.5 - steps(p, vB.x), 0., 1.);
    else if (K == 13) a = clamp(.5 - (abs(steps(p, vB.x) + vB.y * .5) - vB.y * .5), 0., 1.);
    else if (K == 14) { float r = vA.z; a = clamp(.5 + r - length(e), 0., 1.); vec2 n = e / r; float z = sqrt(clamp(1. - dot(n, n), 0., 1.)), l = clamp(.35 + .75 * (z * .6 - n.x * .45 - n.y * .62), 0., 1.), hi = pow(clamp(z * .62 - n.x * .42 - n.y * .66, 0., 1.), 34.); vec3 b = vB.w > .5 ? vec3(.945, .906, .855) : dark ? vec3(.290, .318, .251) : vec3(.812, .776, .714); c = mix(mix(b, vec3(.431, .384, .314), .75), b, l); c = mix(c, vec3(.914, .788, .824), pow(1. - z, 2.) * .35); c = mix(c, vec3(.788, .863, .816), .18 * clamp(n.y, 0., 1.)); c = mix(c, vec3(1), hi * (vB.w > .5 ? .95 : .35)); }
    else if (K == 15) { vec2 q = max(abs(e) / vA.zw, 1e-4); float f = pow(pow(q.x, .42) + pow(q.y, .42), 1. / .42); a = clamp(.6 - (f - 1.) * vA.w * .30, 0., 1.); }
    else if (K == 16) { a = clamp(.5 - box(p, vB.x), 0., 1.); vec3 g = vec3(0); float w = 0., turn = 6.2832 * fract(52.9829189 * fract(dot(floor(p), vec2(.06711056, .00583715)))); for (int i = 0; i < 56; i++) { float r = sqrt((float(i) + .5) / 56.), t = float(i) * 2.399963 + turn, m = exp(-r * r * 2.2); g += min(textureLod(scene, (p + vec2(cos(t), sin(t)) * r * 34. * s) / k.res.xy, 0.).rgb, vec3(3)) * m; w += m; } c = mix(tone(g / w, p / k.res.xy), c, op); op = 1.; }
    else if (K == 17) { float t = 16. * s, n = abs(e.y) / vA.w, x = abs(e.x) - (vA.z - 2. * s) + 11. * s * (1. - n); a = clamp(.5 - max(x * .8, abs(e.y) - vA.w), 0., 1.); float v = n * sign(e.y) * .5 + .5, X = p.x / s; c *= .86 + .22 * sin(v * 3.14) + .10 * sin(X * .035 + v * 1.4) + .05 * sin(X * .09); }
    a *= op; o = vec4(clamp(c, 0., 1.) * a, a);
}
