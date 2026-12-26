#version 450
#include "common.glsl"
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 2) in vec4 vF;
layout(location = 0) out vec4 o;
vec3 T(int l, float s) { return texture(tex, vec3(vP.x / s, vP.z / s, float(l))).rgb; }
float S(float a, float b, float x) { return smoothstep(0.0, 1.0, (x - a) / (b - a)); }
// small leaves lying around: x how much of one is here, y which one it is, z its shade: a vein down the middle and one half darker
vec3 litter(vec2 p, float size, float much) { vec2 c = floor(p), f = p - c - 0.5; float r = h21(c + 3.0), a = r * 6.28; f -= (vec2(h21(c + 9.0), h21(c + 14.0)) - 0.5) * 0.5; f = vec2(f.x * cos(a) - f.y * sin(a), f.x * sin(a) + f.y * cos(a)); f /= size; f.y += 0.14 * f.x * f.x - 0.05; float w = (fwidth(p.x) + fwidth(p.y)) * 0.9 / size, half_ = 0.55 * (1.0 - f.x * f.x) * (1.0 - 0.35 * f.x), d = abs(f.y) - half_; return vec3(smoothstep(w, -w, d) * step(abs(f.x), 1.0) * step(h21(c + 21.0), much), r, 1.0 - 0.38 * smoothstep(0.05 + w, 0.0, abs(f.y)) * smoothstep(0.6, 0.1, w) - 0.22 * step(0.0, f.y)); }
void main() {
    vec3 g = T(L_GRASS, 3.1); float lu = dot(g, vec3(0.21, 0.72, 0.07)), wob = (lu - 0.22) * -1.1, nz = fb(vP.xz * 0.55), y = vP.y, far = length(vP - u.cam.xyz), out_ = 1.0 - island(vP), grass; g *= nz * 0.9 + 0.58; g = mix(g, T(L_GRASS, 7.3) * 1.05, 0.25);
    vec4 se = u.seas * out_; lu = dot(g, vec3(0.21, 0.72, 0.07)); g = mix(g, g * vec3(1.02, 1.10, 0.90), se.x); g = mix(g, mix(g, lu * vec3(1.55, 0.98, 0.30), 0.62), se.z); g = mix(g, lu * vec3(1.05, 0.98, 0.62), se.w * 0.6);
    vec3 s = T(L_SAND, 2.1); s = mix(s, vec3(0.43, 0.25, 0.09), S(-0.14, -0.27, y)); float lap = y + (nz - 0.5) * 0.12 + 0.018 * sin(u.cam.w * 0.9 + vP.x * 0.35); s = mix(s, vec3(0.90, 0.96, 0.90), S(-0.325, -0.30, lap) * S(-0.245, -0.275, lap) * 0.9);
    vec3 c = mix(g, T(L_PATH, 2.3), S(-0.03, 0.06, vF.x + wob)); c = mix(c, s, S(-0.03, 0.06, vF.y + wob)); c = mix(c, T(L_SOIL, 1.3), S(-0.03, 0.06, vF.z + wob)); grass = S(0.02, -0.12, max(max(vF.x, vF.y), vF.z) + wob);
    float e = S(-0.16, -0.02, vF.x + wob) * S(0.03, -0.02, vF.x + wob); c *= 1.0 - 0.28 * e; e = S(-0.16, -0.02, vF.y + wob) * S(0.03, -0.02, vF.y + wob); c *= 1.0 - 0.2 * e;
    // fallen leaves in autumn, petals in spring; from far away only their color is left
    float near_ = smoothstep(34.0, 18.0, far), dry = S(0.08, -0.10, vF.y), patch_ = smoothstep(0.35, 0.65, vn(vP.xz * 0.23 + 5.0)); if (se.z > 0.01 && near_ > 0.0) for (int i = 0; i < 2; i++) { vec3 q = litter(vP.xz * (i == 0 ? 4.1 : 5.3) + float(i) * 31.7, 0.36, 0.10 + 0.42 * patch_); c = mix(c, mix(vec3(0.62, 0.30, 0.04), vec3(0.50, 0.10, 0.03), q.y) * q.z,q.x * se.z * near_ * dry); }
    if (se.x > 0.01 && near_ > 0.0) { vec3 q = litter(vP.xz * 7.9, 0.24, 0.05 + 0.18 * patch_); c = mix(c, mix(vec3(0.74, 0.42, 0.50), vec3(0.72, 0.68, 0.62), step(0.6, q.y)) * (0.45 + 0.55 * q.z),q.x * se.x * near_ * grass * 0.9); }
    // snow: thick on grass, trodden thin on the path, none where the sea reaches
    vec3 n = normalize(vN); float trod = max(S(-0.10, 0.10, vF.x + wob * 0.6), 0.6 * S(-0.05, 0.1, vF.z)), sn = se.w * S(-0.12, 0.12, y + (nz - 0.5) * 0.18) * smoothstep(0.55, 0.8, n.y) * (1.0 - trod * smoothstep(0.30, 0.62, nz + lu * 0.35) * 0.85); vec3 snow = vec3(0.55, 0.61, 0.69) * (0.86 + 0.20 * vn(vP.xz * 0.7) + 0.10 * vn(vP.xz * 5.0) + 0.06 * vn(vP.xz * 23.0)); c = mix(c, snow, clamp(sn, 0.0, 1.0) * 0.96);
    float wet = u.wx.z * (1.0 - clamp(sn, 0.0, 1.0)), hard = 1.0 - grass, pud = wet * hard * smoothstep(0.50, 0.62, vn(vP.xz * 0.8 + 11.0)) * S(0.16, 0.24, y); c *= 1.0 - 0.34 * wet - 0.18 * pud; if (u.wx.x > 0.05 && far < 22.0) c += rings(vP.xz, u.cam.w) * u.wx.x * 0.10 * hard * u.skyC.w;
    o = vec4(tone(haze(lit(c, n, vP, vF.w, wet * hard * 0.30 + pud * 0.40, 0.0, shadow(vP, n)), vP)), 1);
}
