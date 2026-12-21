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
        vec2 p = d.xz / (d.y + 0.10); vec2 t = vec2(u.cam.w * 0.0009, u.cam.w * 0.0004); float n = texture(noiseTex, p * 0.045 + t).r * 0.62 + texture(noiseTex, p * 0.17 + t * 2.0).a * 0.28 + texture(noiseTex, p * 0.55 + t * 3.0).r * 0.10;
        float cv = u.misc.y; float a = smoothstep(0.66 - cv * 0.42, 0.86 - cv * 0.38, n); float n2 = texture(noiseTex, p * 0.045 + t + u.sun.xz * 0.012).r * 0.62 + texture(noiseTex, p * 0.17 + t * 2.0 + u.sun.xz * 0.02).a * 0.28;
        float lt = sat(0.62 + (n - n2 - 0.05) * 3.5); vec3 cl = mix(u.horizon.rgb * 0.62 + u.skyTop.rgb * 0.25, u.horizon.rgb * 0.9 + u.sunCol.rgb * (0.10 + 0.18 * pow(s, 4.0)), lt);
        c = mix(c, cl, a * smoothstep(0.015, 0.16, d.y) * 0.92);
    }
    // far mountains, three ranges fading into the haze
    float az = atan(d.x, -d.z) / 6.2831853; float el = d.y / max(length(d.xz), 1e-3);
    float H = region == 2 ? 0.26 : region == 1 ? 0.11 : region == 3 ? 0.07 : region == 4 ? 0.13 : 0.10;
    for (int i = 0; i < 3; i++) {
        float k = 2.0 + float(i); float r = ridge(az, k, 0.13 + float(i) * 0.29); float base = H * (1.0 - float(i) * 0.27);
        if (region == 0 || region == 4) r = mix(r, floor(r * 6.0 + 0.5) / 6.0, 0.72);
        float top = base * (r * 1.7 - 0.36); if (region == 3) top *= smoothstep(-0.2, 0.7, cos((az + 0.25) * 6.2831853));
        float m = smoothstep(top + fwidth(el) * 1.2, top, el) * smoothstep(0.0, 0.010, top); vec3 rock = region == 0 ? vec3(0.50, 0.30, 0.20) : region == 4 ? vec3(0.54, 0.25, 0.15) : region == 1 ? vec3(0.09, 0.14, 0.10) : region == 3 ? vec3(0.22, 0.23, 0.17) : vec3(0.23, 0.24, 0.28);
        if (region == 2) rock = mix(rock, vec3(0.85, 0.89, 0.97), smoothstep(-0.01, 0.05, el - top * 0.45 + (texture(noiseTex, vec2(az * 40.0, el * 6.0)).r - 0.5) * 0.09));
        float sl = ridge(az + 0.004, k, 0.13 + float(i) * 0.29) - r; vec3 lt = hemi(vec3(0.0, 1.0, 0.0)) + u.sunCol.rgb * sat(0.35 + sl * 3.0 + (texture(noiseTex, vec2(az * k * 5.0 + el * 1.5, el * 3.5 + float(i) * 0.3)).r - 0.5) * 1.5) * 0.5;
        float haze = mix(1.0, 0.80 - float(i) * 0.17, smoothstep(-0.03, max(top * 0.7, 0.02), el)); c = mix(c, mix(rock * lt, skyBase(vec3(d.x, 0.02, d.z)), haze), m);
    }
    if (d.y < 0.0 && region == 3) c = mix(c, vec3(0.015, 0.09, 0.11) + skyBase(vec3(d.x, 0.05, d.z)) * 0.55, smoothstep(0.0, -0.01, d.y) * 0.6);
    o = vec4(c, 1.0);
}
