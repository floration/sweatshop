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
        if (u.sky2.x > 0.0) {     // the Milky Way, and stars that twinkle more the lower they are
            vec2 st = vec2(atan(d.x, -d.z) / 6.2831853 + 0.5, acos(d.y) / PI); vec3 t = textureLod(starTex, st, 0.0).rgb; float tw = textureLod(noiseTex, st * vec2(60.0, 30.0) + u.cam.w * 0.13, 0.0).g;
            c += pow(t, vec3(2.2)) * u.sky2.x * mix(1.0, 0.45 + 1.1 * tw, exp(-d.y * 3.0) * 0.9) * smoothstep(0.0, 0.22, d.y) * (u.glow.w > 1.5 ? 1.0 - 0.8 * pow(s, 24.0) : 1.0);
        }
        if (u.glow.w > 1.5) {     // the moon, a few days short of full
            vec3 m = u.sun.xyz, r = normalize(cross(m, vec3(0.0, 1.0, 0.0))), up = cross(r, m); vec2 p = vec2(dot(d, r), dot(d, up)) / 0.026; float l2 = dot(p, p);
            c += vec3(0.45, 0.60, 0.95) * (pow(s, 700.0) * 0.16 + pow(s, 40.0) * 0.030);
            if (s > 0.99 && l2 < 1.1) { vec3 n = vec3(p, sqrt(max(1.0 - l2, 0.0))); float sea = textureLod(noiseTex, p * 0.13 + 0.31, 0.0).r, pit = textureLod(noiseTex, p * 0.55, 0.0).a;
                vec3 mc = vec3(1.0, 0.95, 0.84) * 0.52 * (0.95 - 0.58 * smoothstep(0.42, 0.56, sea) + (pit - 0.5) * 0.30) * smoothstep(-0.08, 0.35, dot(n, normalize(vec3(-0.62, 0.22, 0.62)))); c = mix(c, c * 0.6 + mc, smoothstep(1.04, 0.96, sqrt(l2))); }
        }
        else if (u.glow.w > 0.5) c += u.sunCol.rgb * smoothstep(0.99962, 0.99978, s) * 22.0 * (1.0 - u.misc.y * 0.9);
        vec2 p = d.xz / (d.y + 0.10); vec2 t = vec2(u.cam.w * 0.0009, u.cam.w * 0.0004); // billows painted by bake.frag, and thin streaks high above them
        p *= 0.62; vec3 b1 = texture(matTex, vec3(p * 0.16 + t, M_CLOUD)).rgb, b2 = texture(matTex, vec3(p.yx * 0.41 + t * 2.0, M_CLOUD)).rgb; float n = b1.r * 0.72 + b2.r * 0.30, n2 = b1.g * 0.72 + b2.g * 0.30;
        float cv = u.misc.y; float a = smoothstep(0.62 - cv * 0.52, 0.80 - cv * 0.40, n); a = max(a, 0.35 * smoothstep(0.30, 0.75, b1.b) * smoothstep(0.10, 0.35, cv));
        float lt = sat(0.60 + (n - n2) * 2.6 - 0.25 * smoothstep(0.5, 1.0, n)); vec3 cl = mix(u.horizon.rgb * 0.62 + u.skyTop.rgb * 0.25, u.horizon.rgb * 0.9 + u.sunCol.rgb * (0.10 + 0.18 * pow(s, 4.0)), lt);
        if (u.sky.w > -0.5) { float low = smoothstep(0.42, 0.10, u.sun.y) * step(u.glow.w, 1.5); vec3 rim = skyBase(normalize(vec3(d.x, 0.07 * length(d.xz), d.z))); cl = mix(cl, mix(c * 0.72 + rim * 0.10, rim * 1.25 + u.sunCol.rgb * 0.05, lt), low); }     // low sun: lit from below, by the part of the sky they stand over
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
        float haze = mix(1.0, 0.80 - float(i) * 0.17, smoothstep(-0.03, max(top * 0.7, 0.02), el)); if (region == 6 && night > 0.3) haze *= 0.62; c = mix(c, mix(rock * lt, hazeAt(vec3(d.x, 0.02, d.z)), haze), m);
        if (region == 5 && night > 0.3) { vec2 w = vec2(az * k * 280.0, el * 260.0); float on = step(0.62, fract(sin(dot(floor(w), vec2(12.9898, 78.233))) * 43758.5)); vec2 fw = fract(w); c += vec3(0.85, 0.55, 0.28) * on * step(0.25, fw.x) * step(0.35, fw.y) * m * night * 0.32; }
        if (region == 6 && i == 0) {     // lava down its side, and what comes out of the top
            float da = (az - 0.045) * 6.2831853, wob = (texture(noiseTex, vec2(el * 1.7, 0.31)).r - 0.5) * 0.16 * smoothstep(0.25, 0.05, el); float run = smoothstep(0.007, 0.0, abs(da - wob)) + smoothstep(0.005, 0.0, abs(da + 0.035 + wob * 1.6)) * step(el, 0.19);
            c += vec3(2.6, 0.60, 0.07) * run * m * smoothstep(0.02, 0.10, el) * mix(0.55, 1.2, night);
            float up = max(el - 0.225, 0.0), wide = 0.10 + up * 0.75; float body = smoothstep(wide, wide * 0.25, abs(da - up * 0.55 + (texture(noiseTex, vec2(el * 0.9 - u.cam.w * 0.004, 0.7)).r - 0.5) * 0.22)) * smoothstep(0.0, 0.03, up) * smoothstep(1.5, 0.5, up); float puff = texture(noiseTex, vec2(da * 0.55, el * 0.7 - u.cam.w * 0.006)).r * 0.7 + texture(noiseTex, vec2(da * 1.9, el * 2.1 - u.cam.w * 0.010)).a * 0.3;
            c = mix(c, u.horizon.rgb * 0.42 * (0.55 + puff * 0.8) + vec3(1.3, 0.28, 0.04) * exp(-up * 16.0) * mix(0.35, 0.8, night), body * smoothstep(0.30, 0.55, puff) * 0.92);
            float er = u.misc2.w; if (er > 0.01) {     // and when it goes off: a column of ash lit from inside, a fountain of lava, streams down every side
                float wd = (0.045 + up * 0.62 + 0.42 * up * up) * mix(0.3, 1.0, er), q1 = texture(noiseTex, vec2(da * 1.1, el * 1.15 - u.cam.w * 0.045)).r, q2 = texture(noiseTex, vec2(da * 3.4 + 0.3, el * 3.6 - u.cam.w * 0.10)).a, dn = q1 * 0.62 + q2 * 0.42; float col = smoothstep(1.0, 0.62, abs(da - up * 0.12) / wd + (dn - 0.5) * 1.1) * smoothstep(0.0, 0.015, up) * smoothstep(1.25 * er + 0.01, 0.55 * er, up);
                vec3 ash = vec3(0.045, 0.038, 0.036) * (0.4 + dn * 1.7) + u.sunCol.rgb * 0.018 * smoothstep(0.45, 0.70, dn); ash += vec3(3.4, 0.62, 0.05) * exp(-up * 7.0) * smoothstep(0.62, 0.36, dn) + vec3(1.0, 0.13, 0.015) * exp(-up * 3.2) * smoothstep(0.56, 0.40, q2) * 0.8; c = mix(c, ash, col * er);
                float jet = texture(noiseTex, vec2(da * 9.0, el * 1.3 - u.cam.w * 0.42)).r, fw = 0.018 + up * 0.42; c += vec3(5.5, 1.35, 0.14) * smoothstep(fw, fw * 0.2, abs(da)) * smoothstep(0.36, 0.70, jet + 0.16 * exp(-up * 9.0)) * smoothstep(0.27, 0.02, up) * step(0.0002, up) * er * 1.5;
                float rv = texture(noiseTex, vec2(da * 5.0 + el * 0.8, el * 0.55 + u.cam.w * 0.012)).b; c += vec3(3.4, 0.62, 0.05) * smoothstep(0.050, 0.012, abs(rv - 0.5)) * m * smoothstep(0.42, 0.05, abs(da)) * smoothstep(0.03, 0.12, el) * er; }
        }
    }
    if (d.y < 0.0 && region == 3) c = mix(c, vec3(0.015, 0.09, 0.11) + skyBase(vec3(d.x, 0.05, d.z)) * 0.55, smoothstep(0.0, -0.01, d.y) * 0.6);
    o = vec4(safe(c, vec3(60.0, 60.0, 0.0)), 1.0);
}
