#version 450
#include "common.glsl"
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 2) in vec2 vUv; layout(location = 3) in vec4 vC; layout(location = 4) flat in uvec4 vM; layout(location = 5) in vec3 vL; layout(location = 6) in vec3 vLn; layout(location = 7) in float vAo; layout(location = 8) flat in vec4 vK;
layout(location = 0) out vec4 o; layout(set = 0, binding = 9) uniform sampler2DArray photos;
void main() {
    vec3 n = normalize(vN), alb = lin(vC.rgb), v = u.cam.xyz - vP; float a = 1.0, layer = float(vM.x), gloss = float(vM.z) / 255.0; vec3 t;
    if (vM.y == 2u) { vec4 q = texture(tex, vec3(vUv.x, 1.0 - vUv.y, layer)); a = clamp((q.a - 0.5) / max(fwidth(q.a), 0.001) + 0.5, 0.0, 1.0); t = q.rgb * (4.3 / 1.72); if (a < 0.05) discard; }
    else if (vM.y == 1u) { vec3 b = pow(abs(normalize(vLn)), vec3(5.0)); b /= b.x + b.y + b.z; vec3 q = vL * vUv.x; t = texture(tex, vec3(-q.z, -q.y, layer)).rgb * b.x + texture(tex, vec3(q.x, q.z, layer)).rgb * b.y + texture(tex, vec3(q.x, -q.y, layer)).rgb * b.z; }
    else t = texture(tex, vec3(vUv.x, 1.0 - vUv.y, layer)).rgb;
    if (vM.y != 2u && dot(n, v) < 0.0) n = -n;
    alb *= t * 1.72;
    if (vK.w < 0.0) {   // a photo the player took, on the board next to a piece (the model "sheet", 0.80 by 0.60)
        alb = lin(texture(photos, vec3(vL.x / 0.80 + 0.5, 0.5 - vL.y / 0.60, -vK.w - 1.0)).rgb); vec3 c = lit(alb, n, vP, 1.0, 0.0, 0.05, 1.0) * 0.6 + alb * 0.7; o = vec4(tone(c), 1); return; }
    float kind = floor(vK.w * 0.5 + 0.01); bool fades = vK.w - kind * 2.0 > 0.5;
    if (fades) {   // whatever stands between the camera and the player thins out
        vec3 d = u.who.xyz + vec3(0, 1.0, 0) - u.cam.xyz, w = vP - u.cam.xyz; float L = length(d); d /= L; float k = dot(w, d), r = length(w - d * k); float f = smoothstep(0.75, 1.7, r + max(0.0, k - L + 1.4) * 2.0); vec2 q = floor(gl_FragCoord.xy); float by = fract(dot(q, vec2(0.5, 0.25)) + fract(q.y * 0.5) * 0.5); f = max(f, 0.22 * (1.0 - u.camF.w)); if (f < by + 0.02 && f < 0.99) discard; }
    float glow = 0.0; vec3 glowC = vec3(1.0, 0.74, 0.36); if (kind > 0.5 && kind < 19.5) {   // what the seasons and the weather do to scenery
        float out_ = 1.0 - island(vP), nz = vn(vP.xz * 1.9 + vP.y * 1.3); bool leaves = vM.x >= 5u && vM.x <= 7u;
        if (kind > 1.5 && kind < 17.5 && leaves) {
            bool fruit = kind > 9.5; float v = (fruit ? kind - 10.0 : kind - 2.0) / 7.0, g = dot(alb, vec3(0.21, 0.72, 0.07)); vec3 fall = mix(vec3(1.75, 0.98, 0.16), vec3(1.65, 0.36, 0.09), smoothstep(0.25, 0.85, v + (nz - 0.5) * 0.5)); if (v < 0.2) fall = mix(fall, vec3(1.15, 1.05, 0.22), 0.6);
            alb = mix(alb, fall * g * 1.25, u.seas.z * out_ * (0.75 + 0.25 * nz)); alb = mix(alb, alb * vec3(1.10, 1.10, 0.86), u.seas.x * out_ * 0.7);
            if (fruit) { float b = smoothstep(0.36, 0.60, vn(vL.xy * 5.0 + vL.z * 4.1) * 0.62 + vn(vL.zy * 9.0 + 3.0) * 0.38); vec3 bl = kind < 13.5 ? vec3(0.95, 0.52, 0.62) : vec3(0.95, 0.90, 0.80); alb = mix(alb, bl * (0.55 + g * 2.2), b * u.seas.x * out_ * 0.92); }
            alb = mix(alb, vec3(g) * vec3(1.05, 0.98, 0.78), u.seas.w * out_ * 0.45); }
        float up = smoothstep(0.35, 0.72, n.y + (nz - 0.5) * 0.45), sn = u.seas.w * out_ * up * smoothstep(0.25, 0.6, vAo + 0.15 * nz); if (vM.y == 2u) sn *= 0.85; alb = mix(alb, vec3(0.62, 0.67, 0.74), sn); gloss = mix(gloss, 0.12, sn);
        float wet = u.wx.z * (0.35 + 0.65 * vAo); alb *= 1.0 - 0.28 * wet * (1.0 - sn); gloss = max(gloss, wet * 0.42 * step(0.0, n.y + 0.4) * (leaves ? 0.4 : 1.0));
        if (vM.x == 24u) glow = 1.0; if (kind > 17.5 && kind < 18.5 && vL.y > 2.16 && vL.y < 2.49) glow = 1.6; if (kind > 18.5 && length(vL.xz - vec2(-0.713, 0.759)) < 0.118 && vL.y > 2.093 && vL.y < 2.352) glow = 1.6; }
    if (kind > 19.5 && vC.g > 0.5 && vC.r > 0.4 && vC.b < 0.45) { glow = 2.6; glowC = vec3(0.72, 1.0, 0.20); }
    vec3 c = lit(alb, n, vP, vAo, gloss, 0.32, shadow(vP, n)); if (kind < 19.5) c += (alb + 0.1) * vK.x * mix(max(u.skyC.w, 0.45), 1.0, u.camF.w); if (glow > 0.0) c = mix(c, glowC * glow, u.sunC.w * (kind > 19.5 ? vK.x : 1.0) * (1.0 - u.camF.w) * 0.95); o = vec4(tone(haze(c, vP)), a);
}
