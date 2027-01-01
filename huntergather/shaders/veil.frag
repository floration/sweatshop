#version 450
#extension GL_GOOGLE_include_directive : require
// The veils of the slides (src\slidelife.h): flat pictures of light, falling sand, water, lava and mist that slide over themselves. vM.x is which one, vM.z how much of it, vUv across (0 to 1) and down in meters, vAo 1 at its top and 0 at its foot
#include "common.glsl"
#include "push.glsl"
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 2) in vec2 vUv; layout(location = 3) in vec4 vC; layout(location = 4) flat in uvec4 vM; layout(location = 5) in vec3 vL; layout(location = 6) in vec3 vLn; layout(location = 7) in float vAo; layout(location = 8) flat in vec4 vK; layout(location = 9) in vec3 vQ; layout(location = 10) flat in float vFace;
layout(location = 0) out vec4 o;      // already multiplied with how much it covers: covering nothing it only adds light
void main() {
    float t = u.cam.w, much = float(vM.z) / 255.0; vec3 v = u.cam.xyz - vP; float d = length(v); v /= max(d, 1e-4); float side = abs(dot(normalize(vN), v)), air = exp(-max(d - 9.0, 0.0) * u.sh.z), x = vUv.x, y = vUv.y, edge = smoothstep(0.0, 0.16, x) * smoothstep(1.0, 0.84, x), near = smoothstep(0.7, 4.5, d); vec3 c = lin(vC.rgb), back = tone(far_(-v)); int kind = int(vM.x);
    float seed = fract(dot(vec3(vC.rgb), vec3(3.1, 7.7, 1.3)) + float(vM.z) * 0.137);
    if (kind == 0) {      // a shaft of light, with dust that drifts through it
        float a = sin(clamp(x, 0.0, 1.0) * 3.1416); a *= a; float s = 0.45 + 0.9 * vn(vec2(x * 5.0 + seed * 40.0 + t * 0.05, t * 0.11)) * (0.6 + 0.8 * vn(vec2(x * 13.0 - t * 0.07, y * 0.05 + seed * 9.0)));
        a *= s * smoothstep(0.018, 0.16, vAo) * mix(1.0, 0.55, vAo) * smoothstep(1.0, 0.75, vAo) * smoothstep(0.10, 0.60, side) * near * (0.25 + 0.75 * air) * much; o = vec4(tone(c * 1.1) * a * 0.62, 0.0); return; }
    if (kind == 1) {      // sand that runs down in threads
        float f = t * 8.5, n = vn(vec2(x * 17.0 + seed * 50.0, y * 0.42 - f * 0.55)) * 0.55 + vn(vec2(x * 41.0 + seed * 9.0, y * 0.95 - f)) * 0.45, gap = vn(vec2(x * 4.0 + seed * 20.0 + t * 0.12, t * 0.35)); float a = smoothstep(0.30, 0.62, n * (0.55 + 0.75 * gap)) * edge * smoothstep(0.0, 0.12, vAo) * smoothstep(1.0, 0.9, vAo) * smoothstep(0.04, 0.3, side) * much * near;
        a = max(a, 0.30 * edge * gap * smoothstep(0.0, 0.12, vAo) * smoothstep(1.0, 0.9, vAo) * near * much); vec3 q = tone(c * (0.55 + 0.75 * n) * (u.skyC.rgb + u.sunC.rgb * 0.7)); q = mix(back, q, air); o = vec4(q * a, a); return; }
    if (kind == 2) {      // a waterfall
        float f = t * 9.0, w = x + 0.02 * sin(y * 1.7 - f * 0.6), n = vn(vec2(w * 11.0 + seed * 30.0, y * 0.36 - f * 0.55)) * 0.6 + vn(vec2(w * 27.0, y * 0.8 - f)) * 0.4, foam = smoothstep(0.42, 0.75, n + 0.25 * smoothstep(0.3, 0.0, vAo) + 0.18 * (1.0 - edge)); float a = (0.42 + 0.55 * foam) * smoothstep(0.0, 0.05, x) * smoothstep(1.0, 0.95, x) * smoothstep(0.0, 0.35, vAo) * smoothstep(0.02, 0.25, side) * much;
        vec3 q = tone(mix(c * 0.55, vec3(1.0), foam) * (u.skyC.rgb * 0.9 + u.sunC.rgb * 0.55)); q = mix(back, q, air); o = vec4(q * a, a); return; }
    if (kind == 3) {      // lava: crust that breaks up and glows
        float f = t * 2.1, n = vn(vec2(x * 5.0 + seed * 30.0, y * 0.45 - f * 0.55)) * 0.6 + vn(vec2(x * 12.0, y * 1.0 - f)) * 0.4, hot = smoothstep(0.30, 0.60, n + 0.12 * sin(x * 3.1416)); vec3 q = mix(vec3(0.42, 0.020, 0.012), vec3(2.6, 0.62, 0.05), hot) + vec3(1.2, 1.1, 0.4) * smoothstep(0.62, 0.82, n); float a = smoothstep(0.0, 0.05 + 0.05 * vn(vec2(y * 0.8 - f, 3.0)), x) * smoothstep(1.0, 0.95 - 0.05 * vn(vec2(y * 0.8 - f, 9.0)), x) * smoothstep(0.0, 0.12, vAo); o = vec4(mix(back, tone(q), mix(air, 1.0, 0.35)) * a, a); return; }
    if (kind == 4) {      // a bank of mist
        vec2 q = vec2(x * 2.0 - 1.0, vAo * 2.0 - 1.0); float a = smoothstep(1.0, 0.0, length(q)) * smoothstep(0.25, 0.75, fb(vec2(x * 4.0 + t * 0.05 + seed * 9.0, y * 0.45 - t * 0.02)) + 0.18) * smoothstep(2.0, 11.0, d) * smoothstep(0.05, 0.5, side) * much; vec3 h = tone(c * (u.skyC.rgb * 0.55 + u.sunC.rgb * 0.16) * u.skyC.w); h = mix(back * 1.25, h, 0.3 + 0.7 * air); o = vec4(h * a, a * 0.85); return; }
    if (kind == 6) {      // a pane of a tank in the museum, with the water behind it (src\habitat.h). x and y in meters
        float web = caustic(vec2(x * 1.5 + y * 0.35, y * 0.9)), rays = vn(vec2(x * 2.3 + y * 0.9 + t * 0.06, t * 0.13)) * vn(vec2(x * 5.1 + y * 1.1 - t * 0.09, 4.0)), s = x * 0.55 - y * 0.40 + (v.x - v.z * 0.4) * 0.9, f = fract(s * 0.62), shine = smoothstep(0.10, 0.12, f) * smoothstep(0.22, 0.20, f) + 0.6 * smoothstep(0.245, 0.255, f) * smoothstep(0.285, 0.275, f), a = much * mix(1.0, 0.55, vAo);
        o = vec4(tone(c * 0.85) * a + tone(c * 0.6 + 0.5) * (web * 0.11 * (0.35 + 0.65 * vAo) + rays * 0.30 * vAo * vAo) + vec3(0.055) * shine + vec3(0.30, 0.34, 0.36) * pow(1.0 - side, 4.0), a); return; }
    if (kind == 7) {      // still water from above: a tank, a pond, the edge of a beach
        vec2 r = ripple(vP.xz * 2.4); vec3 n = normalize(vec3(r.x * 0.30, 1.0, r.y * 0.30)); float fr = pow(1.0 - max(dot(n, v), 0.0), 3.0), web = caustic(vP.xz * 1.6 + r * 0.08), a = clamp(much * (0.80 + 0.5 * fr), 0.0, 1.0); vec3 sun = reflect(-v, n); float spark = pow(max(dot(sun, normalize(u.sun.xyz)), 0.0), 60.0);
        o = vec4(tone(c * (0.75 + 0.55 * web)) * a + vec3(0.16) * web * web * much + vec3(0.55, 0.62, 0.66) * fr * 0.35 + vec3(0.5) * spark, a); return; }
    if (kind == 8 || kind == 9) {      // in the desert (src\desertland.h): 8 the turning column of a dust devil, 9 sand that the wind takes off the top of a dune
        float a, n; if (kind == 8) { float w = x * 6.2831853 - t * 4.6 + y * 0.75; vec2 q = vec2(cos(w), sin(w)); n = vn(vec2(q.x * 1.5 + 20.0 + seed * 9.0, q.y * 1.5 + y * 0.50 - t * 0.9)) * 0.6 + vn(vec2(q.x * 4.2 + 60.0, q.y * 4.2 + y * 1.5 - t * 2.1)) * 0.4; a = smoothstep(0.26, 0.74, n) * smoothstep(0.0, 0.04, vAo) * smoothstep(1.0, 0.35, vAo) * smoothstep(0.05, 0.75, side) * 0.85; }
        else { n = vn(vec2(x * 9.0 + seed * 30.0, y * 0.34 - t * 2.3)) * 0.6 + vn(vec2(x * 26.0, y * 0.9 - t * 5.5)) * 0.4; a = smoothstep(0.30, 0.78, n + 0.12 * (1.0 - vAo)) * smoothstep(0.0, 0.05, vAo) * pow(1.0 - vAo, 1.3) * smoothstep(0.0, 0.25, x) * smoothstep(1.0, 0.75, x) * 0.80; }
        a *= much * vK.x * near; float clear = exp(-max(d - 8.0, 0.0) * u.pool[1].y); vec3 q = mix(back, tone(c * (0.60 + 0.55 * n) * (u.skyC.rgb + u.sunC.rgb * 0.55)), clear); a *= 0.25 + 0.75 * clear; o = vec4(q * a, a); return; }
    // northern lights: x and y in meters
    float n = vn(vec2(x * 0.22 + t * 0.10, 2.0)) * 0.6 + vn(vec2(x * 0.75 - t * 0.17, 7.0)) * 0.4, ray = 0.55 + 0.45 * vn(vec2(x * 2.6 + t * 0.3, 1.0)), a = smoothstep(0.0, 0.10, vAo) * pow(1.0 - vAo, 1.4) * smoothstep(0.25, 0.75, n) * ray * smoothstep(0.03, 0.25, side) * much; o = vec4(tone(c * 1.3) * a * 0.75 * exp(-d * 0.007), 0.0);
}
