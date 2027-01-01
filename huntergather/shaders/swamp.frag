#version 450
#extension GL_GOOGLE_include_directive : require
// Olive brown water as a PlayStation 2 would have done it: the finished picture of what is below, bent and stained, then the mirrored picture on top of it, then hard white lights.
// Everything is mixed as it is on the screen, not as light, on purpose.
#include "common.glsl"
#include "swamp.glsl"
layout(location = 0) in vec3 vP; layout(location = 1) in float vDeep; layout(location = 0) out vec4 o;
layout(set = 0, binding = 7) uniform sampler2D depthTex; layout(set = 0, binding = 12) uniform sampler2D mirrorTex; layout(set = 0, binding = 13) uniform sampler2D underTex;
float farAt(vec2 uv) { float z = textureLod(depthTex, uv, 0.0).r; return 0.15 * 1400.0 / max(1400.0 - z * (1400.0 - 0.15), 1e-4); }
void main() {
    float t = u.pool[2].z, deep = max(vDeep, 0.0), away = length(vP - u.cam.xyz), fine = smoothstep(34.0, 9.0, away); vec2 g; swampWave(vP.xz, u.pool[2].y - (vP.y - vDeep), g);
    // two bump pictures sliding across each other
    vec2 b = texture(fx, vec3(vP.xz * 0.34 + vec2(t * 0.031, t * 0.017), 0.0)).rg + texture(fx, vec3(vP.zx * 0.61 + vec2(-t * 0.026, t * 0.037), 0.0)).gr - 1.0; g += b * 0.12 * u.pool[0].w * mix(0.35, 1.0, fine); g *= mix(0.55, 1.0, fine); vec2 foot = fwidth(vP.xz); g *= mix(0.12, 1.0, smoothstep(0.55, 0.10, max(foot.x, foot.y))); // waves narrower than a pixel would only sparkle
    vec3 n = normalize(vec3(-g.x, 1.0, -g.y)), v = (u.cam.xyz - vP) / away; float nv = clamp(dot(n, v), 0.0, 1.0); vec2 size = vec2(textureSize(underTex, 0)), uv = gl_FragCoord.xy / size;
    vec2 push = vec2(dot(n.xz, u.camR.xz), -dot(n.xz, normalize(u.camF.xz + 1e-4))) * u.pool[0].w;
    // what lies below. The bent look must not catch something that stands in front of the water
    vec2 low = uv + push * 0.10 * u.pool[1].y * min(1.0, deep * 7.0) * min(1.0, 7.0 / away) * vec2(size.y / size.x, 1.0); low = clamp(low, vec2(0.002), vec2(0.998)); float own = dot(vP - u.cam.xyz, u.camF.xyz); if (farAt(low) < own - 0.02) low = uv; vec3 plain = textureLod(underTex, uv, 0.0).rgb, under = textureLod(underTex, low, 0.0).rgb;
    // mud: brown with olive clouds that drift
    float cloud = texture(fx, vec3(vP.xz * 0.055 + g * 0.05 + vec2(t * 0.004, t * 0.0026), 1.0)).g * 0.65 + texture(fx, vec3(vP.zx * 0.16 - g * 0.05 - vec2(t * 0.006, 0.0), 1.0)).g * 0.35; float sh = shadow(vP, vec3(0, 1, 0)); vec3 mud = mix(mix(pal(0x7e3749u), pal(0xffad5bu), 0.16) * 0.28, mix(pal(0x188163u), pal(0xffcf70u), 0.22) * 0.32, smoothstep(0.30, 0.68, cloud));
    mud = tone(haze(lit(mud, n, vP, 1.0, 0.0, 0.0, sh), vP)); float thick = 0.94 * (1.0 - exp(-deep * 11.0 * u.pool[1].w)); vec3 c = mix(under * mix(vec3(1.0), vec3(0.80, 0.76, 0.52), min(1.0, deep * 9.0)), mud, thick);
    // the mirror
    vec2 up = clamp(uv + push * vec2(0.16 * size.y / size.x, 0.26), vec2(0.002), vec2(0.998)); vec3 mir = textureLod(mirrorTex, up, 0.0).rgb; mir = mix(mir, vec3(dot(mir, vec3(0.3, 0.59, 0.11))), 0.15) * vec3(0.96, 0.97, 0.82); float fres = 0.12 + 0.88 * pow(1.0 - nv, 2.4); c = mix(c, mir, clamp(fres * u.pool[1].x, 0.0, 0.97)); c *= 1.0 + clamp(dot(g, normalize(u.sun.xz)) * -1.5, -0.42, 0.50);      // one side of every wave is darker, which is what makes the rings readable
    // duckweed and scum: mats of small leaves that drift together, open up around whoever wades through them and where a ring runs
    vec2 wp = vP.xz + g * 0.16 + vec2(t * 0.006, -t * 0.004); float mat_ = vn(wp * 0.13 + 7.0) * 0.50 + vn(wp * 0.37 + 3.0) * 0.30 + vn(wp * 1.25) * 0.20; mat_ += 0.07 * smoothstep(0.16, 0.03, deep); for (int i = 0; i < int(u.pool[3].x); i++) mat_ -= 0.34 * smoothstep(1.0, 0.15, length(vP.xz - u.body[i].xy)); for (int i = 0; i < int(u.pool[2].w); i++) { vec4 q = u.rip[i]; mat_ -= 0.16 * q.w * exp(-0.55 * q.z) * smoothstep(0.75, 0.1, length(vP.xz - q.xy)); }
    float cells = 0.0, tone1 = 0.5; for (int i = 0; i < 4; i++) { float an = 0.5 + 0.77 * float(i), ca = cos(an), sa = sin(an); vec2 q = vec2(wp.x * ca - wp.y * sa, wp.x * sa + wp.y * ca) * (13.0 + 4.0 * float(i)) + float(i) * 5.3, e = floor(q); float r1 = h21(e + 60.0), r2 = h21(e + 11.0), r3 = h21(e + 29.0); float l = length(q - e - 0.5 - 0.52 * (vec2(r3, r2) - 0.5)), big = 0.24 + 0.22 * r3; float one = smoothstep(big + 0.06, big - 0.06, l) * step(0.34, r1 + 1.6 * (mat_ - 0.50)); tone1 = mix(tone1, r2, one); cells = max(cells, one); } float fuzz = smoothstep(0.022, 0.05, fwidth(wp.x) + fwidth(wp.y)); cells = mix(cells, 0.82, fuzz); tone1 = mix(tone1, 0.5, fuzz);
    float weed = smoothstep(0.475, 0.545, mat_ + 0.05 * (tone1 - 0.5)) * cells; if (weed > 0.01) { vec3 w = mix(mix(pal(0x5ac949u), pal(0xff8d57u), 0.34) * 0.26, mix(pal(0x9fe551u), pal(0xffad5bu), 0.30) * 0.50, tone1 * 0.55 + 0.45 * vn(wp * 0.6 + 30.0)); w *= 0.72 + 0.56 * vn(wp * 2.3 + 9.0); vec3 nw = normalize(vec3(-g.x * 0.8, 1.0, -g.y * 0.8)); w = tone(haze(lit(w, nw, vP, 1.0, 0.10, 0.0, sh), vP)); c = mix(c, w, weed * 0.96 * smoothstep(0.01, 0.05, deep)); }
    // hard lights: a white one far ahead over the water, which turns with the camera as those old reflection pictures did, and every lamp
    vec3 r = reflect(-v, n), ahead = normalize(vec3(u.camF.x, 0.0, u.camF.z)), L = normalize(ahead * 0.80 + vec3(0.0, 0.62, 0.0) - u.camR.xyz * 0.16); float d = dot(r, L), hot = (smoothstep(0.9915, 0.9950, d) + 0.16 * smoothstep(0.960, 0.978, d)) * smoothstep(0.075, 0.19, length(g)) /* never on flat water, only where a wave tips over */; float day = mix(0.30, 1.0, smoothstep(0.15, 0.7, u.skyC.w));
    vec3 shine = vec3(0.90, 0.92, 0.80) * hot * day * mix(0.75, 1.0, sh); for (int i = 0; i < 16; i++) { vec4 q = u.lamp[i]; if (q.w == 0.0) break; vec3 e = q.xyz - vP; float l = length(e), k = max(0.0, 1.0 - l / 17.0); if (k <= 0.0) continue; float s = dot(r, e / l), halo = smoothstep(0.90, 0.992, s); shine += (q.w < 0.0 ? vec3(0.55, 1.0, 0.25) : vec3(1.0, 0.74, 0.40)) * min(abs(q.w), 1.2) * u.sunC.w * k * (smoothstep(0.9966, 0.9984, s) + 0.26 * halo * halo * halo); }
    if (u.wx.x > 0.05 && away < 24.0) shine += vec3(0.80, 0.84, 0.72) * rings(vP.xz, u.cam.w) * u.wx.x * 0.22 * day * smoothstep(24.0, 12.0, away) * smoothstep(0.01, 0.05, deep);
    float veil = 1.0 - u.hazeC.w * 0.97 * (1.0 - exp(-max(away - 5.0, 0.0) * 0.042 * (0.4 + 0.6 * u.hazeC.w))); c += shine * u.pool[2].x * 0.62 * veil * (1.0 - 0.85 * weed); c = mix(c, tone(u.hazeC.rgb), (1.0 - veil) * 0.55);
    o = vec4(mix(plain, clamp(c, 0.0, 1.0), smoothstep(0.0, 0.045, deep)), 1);
}
