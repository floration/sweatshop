#version 450
#include "common.glsl"
layout(location = 0) in vec2 q; layout(location = 1) flat in float dist; layout(location = 2) flat in float layer; layout(location = 0) out vec4 o;
void main() {
    vec3 d = u.camF.xyz + u.camR.xyz * q.x * u.camR.w - u.camU.xyz * q.y * u.camU.w, p = u.cam.xyz + d * dist; if (p.y < WL) discard;      // the sea writes no depth
    float t = u.cam.w, px = dist * u.camU.w * 2.0 / u.dof.w, a = atan(d.x, d.z) / 6.2831853 + 0.5, y = p.y, al = 0.0; float round_ = 6.2831853 * dist;
    if (isAt(DESERT)) {      // a sand storm: veils of dust and grains that race along with the wind
        vec2 W = p.xz + drift(), w = u.pool[1].zw; float g = dot(W, w), s = dot(W, vec2(-w.y, w.x)), high = p.y + 0.35 * sin(g * 0.21 - t * 0.9), k = u.pool[1].x, v1 = vn(vec2(g * 0.16 - t * 2.1, high * 0.55 + s * 0.20 + layer * 9.0)), v2 = vn(vec2(g * 0.55 - t * 7.5, high * 1.9 + s * 0.6 + layer * 5.0)); al = k * smoothstep(0.30, 0.85, v1 * 0.65 + v2 * 0.35) * (0.24 + 0.16 * smoothstep(4.0, 15.0, dist));
        vec2 c = vec2((g - t * 15.0) / 0.9, (high + s * 0.13) / 0.075 + layer * 40.0), id = floor(c), f = fract(c); float e = h21(id + 500.0), th = max(0.10, px / 0.075); al += step(e, 0.07 * k) * smoothstep(0.5, 0.0, abs(f.y - 0.5) / th * 0.5) * smoothstep(0.0, 0.3, f.x) * smoothstep(0.75, 0.4, f.x) * 0.42 * min(1.0, 0.10 / th + 0.3) * step(dist, 10.0);
        if (al < 0.004) discard; o = vec4(tone(far_(d) * (0.92 + 0.35 * v2)), min(al, 0.8)); return; }
    if (u.wx.x > 0.02) {      // streaks
        float n = floor(round_ / 0.17), x = a * n + (y * 0.05 * u.wx.w) / 0.17, c = floor(x); vec2 id = vec2(mod(c, n) + 1.0, layer * 31.0 + 5.0); float r = h21(id), h = 1.9, v = 8.5 + 2.5 * r, s = (y + t * v) / h + r * 19.0, k = floor(s), e = h21(id + vec2(mod(k, 512.0) * 7.0, 91.0)), f = fract(s);
        float on = step(e, 0.10 + 0.34 * u.wx.x), len = 0.16 + 0.12 * r, w = max(0.0045, px * 0.65), off = abs(fract(x) - 0.2 - 0.6 * h21(id + vec2(3.0, mod(k, 512.0)))) * 0.17; al += on * smoothstep(w + px * 0.5, max(w - px * 0.5, 0.0), off) * smoothstep(0.0, len * 0.3, f) * smoothstep(len, len * 0.8, f) * 0.34 * min(1.0, 0.0065 / w + 0.35) * min(1.0, u.wx.x * 3.0);
    }
    if (u.wx.y > 0.02) {      // flakes
        for (int i = 0; i < 2; i++) { float g = i == 0 ? 0.42 : 0.31, n = floor(round_ / g), v = 0.75 + 0.25 * float(i) + 0.5 * u.wx.w, x = a * n + (0.10 * sin(y * 1.3 + t * 0.6 + layer) + t * u.wx.w * 0.05) / g, s = (y + t * v) / g; vec2 c = vec2(mod(floor(x), n) + 1.0, mod(floor(s), 1024.0) + 1.0 + layer * 37.0 + float(i) * 400.0), f = fract(vec2(x, s)) - 0.5; float e = h21(c); vec2 m = (vec2(h21(c + 11.0), h21(c + 23.0)) - 0.5) * 0.6; float R = max(0.011 + 0.012 * h21(c + 5.0), px * 1.1); al = max(al, step(e, 0.22 + 0.5 * u.wx.y) * smoothstep(R + px, max(R - px, 0.0), length(f - m) * g) * 0.85 * min(1.0, u.wx.y * 3.0)); }
    }
    if (al < 0.01) discard; vec3 c = mix(u.skyC.rgb, u.sunC.rgb, 0.25) * (u.wx.y > 0.02 ? 1.5 : 1.15) + 0.04; o = vec4(tone(c), al * smoothstep(26.0, 8.0, dist) + al * 0.4);
}
