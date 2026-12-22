#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 q; layout(location = 0) out vec4 o;
float ridge(float az, float k, float row) { return texture(noiseTex, vec2(az * k, row)).r * 0.65 + texture(noiseTex, vec2(az * k * 4.0, row + 0.37)).r * 0.26 + texture(noiseTex, vec2(az * k * 13.0, row + 0.11)).a * 0.09; }
void main() {
    vec3 d = normalize(u.camF.xyz + u.camR.xyz * q.x * u.camR.w - u.camU.xyz * q.y * u.camU.w);
    if (u.misc2.x > 0.5) { o = vec4(mix(vec3(0.016, 0.018, 0.025), vec3(0.085, 0.092, 0.120), exp(-abs(d.y) * 5.0)), 1.0); return; }
    vec3 c = skyBase(d); float night = u.skyTop.w; int region = int(u.misc.x + 0.5); float s = max(dot(d, u.sun.xyz), 0.0);
    if (d.y > 0.0) {
        if (night > 0.3) { vec2 p = d.xz / (d.y + 0.35) * 190.0; vec2 i = floor(p), f = fract(p) - 0.5; float h = fract(sin(dot(i, vec2(127.1, 311.7))) * 43758.5); c += vec3(0.8, 0.9, 1.0) * step(0.985, h) * smoothstep(0.25, 0.0, length(f)) * smoothstep(0.03, 0.3, d.y) * (night - 0.3) * 1.3 * (1.0 - u.misc.y); }
        c += u.sunCol.rgb * smoothstep(0.99955, 0.99975, s) * mix(22.0, 7.0, night) * (1.0 - u.misc.y * 0.9);
        vec2 p = d.xz / (d.y + 0.10); vec2 t = vec2(u.cam.w * 0.0009, u.cam.w * 0.0004); // billows painted by bake.frag, and thin streaks high above them
        p *= 0.62; vec3 b1 = texture(matTex, vec3(p * 0.16 + t, M_CLOUD)).rgb, b2 = texture(matTex, vec3(p.yx * 0.41 + t * 2.0, M_CLOUD)).rgb; float n = b1.r * 0.72 + b2.r * 0.30, n2 = b1.g * 0.72 + b2.g * 0.30;
        float cv = u.misc.y; float a = smoothstep(0.62 - cv * 0.52, 0.80 - cv * 0.40, n); a = max(a, 0.35 * smoothstep(0.30, 0.75, b1.b) * smoothstep(0.10, 0.35, cv));
        float lt = sat(0.60 + (n - n2) * 2.6 - 0.25 * smoothstep(0.5, 1.0, n)); vec3 cl = mix(u.horizon.rgb * 0.62 + u.skyTop.rgb * 0.25, u.horizon.rgb * 0.9 + u.sunCol.rgb * (0.10 + 0.18 * pow(s, 4.0)), lt);
        c = mix(c, cl, a * smoothstep(0.015, 0.16, d.y) * 0.92);
    }
    // far mountains, three ranges fading into the haze
    float az = atan(d.x, -d.z) / 6.2831853; float el = d.y / max(length(d.xz), 1e-3);
    float H = region == 2 ? 0.26 : region == 1 ? 0.11 : region == 3 ? 0.07 : region == 4 ? 0.13 : region == 5 ? 0.13 : region == 6 ? 0.17 : region == 7 ? 0.055 : 0.10;
    for (int i = 0; i < 3; i++) {
        float k = 2.0 + float(i); float r = ridge(az, k, 0.13 + float(i) * 0.29); float base = H * (1.0 - float(i) * 0.27);
        if (region == 0 || region == 4) r = mix(r, floor(r * 6.0 + 0.5) / 6.0, 0.72);
        if (region == 5) { float cell = floor((az + 0.5) * k * 70.0), hh = fract(sin(cell * 12.9898 + float(i) * 7.3) * 43758.5); r = 0.24 + r * 0.45 * step(0.12, hh) + 0.34 * hh * hh; }     // a skyline
        float top = base * (r * 1.7 - 0.36);
        if (region == 6 && i == 0) { float da = abs(az - 0.045) * 6.2831853; top = max(top, min(0.245 + (r - 0.5) * 0.02, 0.03 + 0.275 * exp(-da * 2.9) + (r - 0.5) * 0.04)); }     // the volcano
        if (region == 3) top *= smoothstep(-0.2, 0.7, cos((az + 0.25) * 6.2831853));
        float m = smoothstep(top + fwidth(el) * 1.2, top, el) * smoothstep(0.0, 0.010, top); vec3 rock = region == 0 ? vec3(0.50, 0.30, 0.20) : region == 4 ? vec3(0.54, 0.25, 0.15) : region == 1 ? vec3(0.09, 0.14, 0.10) : region == 3 ? vec3(0.22, 0.23, 0.17) : region == 5 ? vec3(0.27, 0.28, 0.31) : region == 6 ? vec3(0.085, 0.070, 0.068) : region == 7 ? vec3(0.085, 0.11, 0.06) : vec3(0.23, 0.24, 0.28);
        if (region == 2) rock = mix(rock, vec3(0.85, 0.89, 0.97), smoothstep(-0.01, 0.05, el - top * 0.45 + (texture(noiseTex, vec2(az * 40.0, el * 6.0)).r - 0.5) * 0.09));
        float sl = ridge(az + 0.004, k, 0.13 + float(i) * 0.29) - r; vec3 lt = hemi(vec3(0.0, 1.0, 0.0)) + u.sunCol.rgb * sat(0.35 + sl * 3.0 + (texture(noiseTex, vec2(az * k * 5.0 + el * 1.5, el * 3.5 + float(i) * 0.3)).r - 0.5) * 1.5) * 0.5;
        float haze = mix(1.0, 0.80 - float(i) * 0.17, smoothstep(-0.03, max(top * 0.7, 0.02), el)); c = mix(c, mix(rock * lt, skyBase(vec3(d.x, 0.02, d.z)), haze), m);
        if (region == 5 && night > 0.3) { vec2 w = vec2(az * k * 280.0, el * 260.0); float on = step(0.62, fract(sin(dot(floor(w), vec2(12.9898, 78.233))) * 43758.5)); vec2 fw = fract(w); c += vec3(0.85, 0.55, 0.28) * on * step(0.25, fw.x) * step(0.35, fw.y) * m * night * 0.32; }
        if (region == 6 && i == 0) {     // lava down its side, and what comes out of the top
            float da = (az - 0.045) * 6.2831853, wob = (texture(noiseTex, vec2(el * 1.7, 0.31)).r - 0.5) * 0.16 * smoothstep(0.25, 0.05, el); float run = smoothstep(0.007, 0.0, abs(da - wob)) + smoothstep(0.005, 0.0, abs(da + 0.035 + wob * 1.6)) * step(el, 0.19);
            c += vec3(2.6, 0.60, 0.07) * run * m * smoothstep(0.02, 0.10, el) * mix(0.55, 1.2, night);
            float up = max(el - 0.225, 0.0), wide = 0.10 + up * 0.75; float body = smoothstep(wide, wide * 0.25, abs(da - up * 0.55 + (texture(noiseTex, vec2(el * 0.9 - u.cam.w * 0.004, 0.7)).r - 0.5) * 0.22)) * smoothstep(0.0, 0.03, up) * smoothstep(1.5, 0.5, up); float puff = texture(noiseTex, vec2(da * 0.55, el * 0.7 - u.cam.w * 0.006)).r * 0.7 + texture(noiseTex, vec2(da * 1.9, el * 2.1 - u.cam.w * 0.010)).a * 0.3;
            c = mix(c, u.horizon.rgb * 0.42 * (0.55 + puff * 0.8) + vec3(1.3, 0.28, 0.04) * exp(-up * 16.0) * mix(0.35, 0.8, night), body * smoothstep(0.30, 0.55, puff) * 0.92);
        }
    }
    if (d.y < 0.0 && region == 3) c = mix(c, vec3(0.015, 0.09, 0.11) + skyBase(vec3(d.x, 0.05, d.z)) * 0.55, smoothstep(0.0, -0.01, d.y) * 0.6);
    o = vec4(c, 1.0);
}
