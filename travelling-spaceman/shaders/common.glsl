struct Inst { vec4 w[3]; vec4 tint; vec4 misc; };
layout(std430, set = 0, binding = 0) readonly buffer InstB { Inst inst[]; };
// man: the spaceman (w: how much of what hides him is cut away). sa, sb, sc: colors of the sky (sa.w: haze). rx, ry, rz: camera axes, scaled for the view (rx.w: map)
layout(std430, set = 0, binding = 1) readonly buffer GlobB { mat4 vp; mat4 sh; vec4 cam, sun, up, man, sa, sb, sc, rx, ry, rz, fix_, foc; } g; // foc: the middle of what is in focus, and how far from it everything is still sharp
layout(push_constant) uniform PC { vec4 a, b; } pc;

float h13(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
float h12(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
vec3 h33(vec3 p) { p = fract(p * vec3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return fract((p.xxy + p.yxx) * p.zyx); }
float vn(vec3 p) { vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(mix(h13(i), h13(i + vec3(1, 0, 0)), f.x), mix(h13(i + vec3(0, 1, 0)), h13(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(h13(i + vec3(0, 0, 1)), h13(i + vec3(1, 0, 1)), f.x), mix(h13(i + vec3(0, 1, 1)), h13(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
float fbm(vec3 p) { float a = 0.5, s = 0.0; for (int i = 0; i < 5; i++) { s += a * vn(p); p = p * 2.03 + 7.1; a *= 0.5; } return s; }
vec3 skySoft(vec3 d) { float t = d.y * 0.5 + 0.5; vec3 c = mix(g.sb.rgb, g.sa.rgb, smoothstep(0.0, 0.9, t)); return c + g.sc.rgb * 0.25 * pow(1.0 - abs(d.y), 3.0); }
