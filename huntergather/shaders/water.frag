#version 450
#include "common.glsl"
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 2) in vec4 vF;
layout(location = 0) out vec4 o;
void main() {
    float t = u.cam.w, d = (vF.x * 0.5 + 0.5) * 4.0, dist = length(vP - u.cam.xyz); vec2 p = vP.xz; vec2 w = vec2(sin(p.y * 0.9 + t * 0.8), cos(p.x * 0.8 + t * 0.7)) * 0.10;
    vec3 a = texture(tex, vec3((p + w) / 2.6 + vec2(t * 0.012, t * 0.008), float(L_WATER))).rgb, b = texture(tex, vec3((p.yx - w) / 3.7 - vec2(t * 0.010, 0.0), float(L_WATER))).rgb, f = texture(tex, vec3(p / 13.0 + vec2(t * 0.004, 0), float(L_WATER))).rgb;
    vec3 c = mix(max(a, b * 0.9), f, smoothstep(18.0, 45.0, dist)); c = mix(c, vec3(0.115, 0.456, 0.631), smoothstep(50.0, 210.0, dist)); c = mix(c * vec3(1.15, 1.25, 1.1), c * vec3(0.72, 0.86, 1.0), smoothstep(0.2, 2.2, d)); c = mix(c, dot(c, vec3(0.3, 0.6, 0.1)) * vec3(0.80, 1.0, 1.05), u.skyA.w * 0.45); if (u.wx.x > 0.05 && dist < 24.0) c += rings(p, t) * u.wx.x * 0.16 * u.skyC.w;
    vec2 k = vec2(sin(p.x * 3.1 + t * 1.3) + sin(p.y * 4.7 - t), cos(p.y * 3.4 + t * 1.1) + sin(p.x * 5.3 + t * 0.8)) * 0.03; vec3 n = normalize(vec3(k.x, 1, k.y)); float sh = shadow(vP, vec3(0, 1, 0));
    vec3 q = lit(c, n, vP, 1.0, 0.75, 0.0, sh); float al = mix(0.42, 0.93, smoothstep(0.0, 1.3, d)); al = max(al, smoothstep(12.0, 60.0, dist));
    float edge = d + 0.035 * sin(t * 1.1 + p.x * 1.7 + p.y * 1.3); float foam = smoothstep(0.085, 0.035, edge); q = mix(q, vec3(1.15) * mix(vec3(u.skyC.w), u.skyC.rgb / 0.671, 0.5), foam); al = max(al, foam * 0.9) * smoothstep(-0.02, 0.012, d); o = vec4(tone(haze(q, vP)), al);
}
