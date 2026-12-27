#version 450
#include "common.glsl"
#include "heavens.glsl"
#include "push.glsl"
#include "bump.glsl"
#include "skins.glsl"
#include "peep.glsl"
// broken things: every shard is the whole model, showing only the part nearest to its own point. The same points are in src\craft.inc
const vec3 SHARD[7] = vec3[7](vec3(0.02, -0.02, 0.30), vec3(-0.24, 0.26, 0.16), vec3(0.22, 0.30, 0.14), vec3(-0.34, -0.06, 0.14), vec3(0.36, -0.04, 0.12), vec3(-0.18, -0.36, 0.18), vec3(0.20, -0.34, 0.16));
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 2) in vec2 vUv; layout(location = 3) in vec4 vC; layout(location = 4) flat in uvec4 vM; layout(location = 5) in vec3 vL; layout(location = 6) in vec3 vLn; layout(location = 7) in float vAo; layout(location = 8) flat in vec4 vK; layout(location = 9) in vec3 vQ; layout(location = 10) flat in float vFace;   // vFace 1: a head, which looks for shadows from above its own hat
layout(location = 0) out vec4 o; layout(set = 0, binding = 9) uniform sampler2DArray photos;
void main() {
    CUT; vec3 n = normalize(vN), alb = lin(vC.rgb), v = u.cam.xyz - vP; float a = 1.0, layer = float(vM.x), gloss = float(vM.z) / 255.0; vec3 t;
    if (vM.y == 2u) { vec4 q = texture(tex, vec3(vUv.x, 1.0 - vUv.y, layer)); a = clamp((q.a - 0.5) / max(fwidth(q.a), 0.001) + 0.5, 0.0, 1.0); t = q.rgb * (4.3 / 1.72); if (a < 0.05) discard; }
    else if (vM.y == 1u) { vec3 b = pow(abs(normalize(vLn)), vec3(5.0)); b /= b.x + b.y + b.z; vec3 q = vL * vUv.x; t = texture(tex, vec3(-q.z, -q.y, layer)).rgb * b.x + texture(tex, vec3(q.x, q.z, layer)).rgb * b.y + texture(tex, vec3(q.x, -q.y, layer)).rgb * b.z; }
    else t = texture(tex, vec3(vUv.x, 1.0 - vUv.y, layer)).rgb;
    if (vM.y != 2u && dot(n, v) < 0.0) n = -n;
    if (vC.a < 0.5) alb = skin(alb, vQ, normalize(vLn));
    alb *= t * 1.72;
    if (vK.w < 0.0) {   // a photo the player took, on the board next to a piece (the model "sheet", 0.80 by 0.60)
        if (vK.w < -100.0) { float s = 1.0 / max(vK.y, 0.01); vec3 q = skyPicture(int(-vK.w - 101.0 + 0.5), vec2(vL.x, vL.y) * s / 0.40, vK.x); o = vec4(q * 0.86 + 0.02, 1); return; }   // or one from the telescope, vK.x: how blurred, vK.y: its size
        alb = lin(texture(photos, vec3(vL.x / 0.80 + 0.5, 0.5 - vL.y / 0.60, -vK.w - 1.0)).rgb); vec3 c = lit(alb, n, vP, 1.0, 0.0, 0.05, 1.0) * 0.6 + alb * 0.7; o = vec4(tone(c), 1); return; }
    if (vK.w > 99.0) {   // vK.y: how much of its longest side it is wide (in percent) and high (behind the point), vK.z: how high its middle is
        vec3 q = vL / 0.34 - vec3(0, vK.z, 0); q += (vec3(vn(q.xy * 13.0), vn(q.yz * 13.0 + 5.0), vn(q.zx * 13.0 + 9.0)) - 0.5) * 0.09; q.xy /= vec2(floor(vK.y) / 100.0, fract(vK.y)); int me = int(vK.w - 100.0 + 0.5), at_ = 0; float a1 = 9.0, a2 = 9.0; for (int i = 0; i < 7; i++) { float e = length(q - SHARD[i]); if (e < a1) { a2 = a1; a1 = e; at_ = i; } else a2 = min(a2, e); } if (at_ != me) discard; bool back = dot(normalize(vN), v) < 0.0; if (back) alb = mix(alb, mix(pal(0x7e3749u), pal(0xffab7cu), 0.30), 0.55); alb = mix(alb, pal(0xffcab8u) * 0.65, smoothstep(0.045, 0.015, a2 - a1) * vK.x); vec3 c = lit(alb, n, vP, 1.0, gloss * 0.6, 0.32, 1.0); o = vec4(tone(c), 1); return; }
    float away = length(v), rough = vM.x == 18u ? 0.065 : vM.x == 12u || vM.x == 13u ? 0.034 : vM.x == 8u ? 0.10 : vM.x == 10u || vM.x == 26u || vM.x == 11u ? 0.050 : vM.x == 14u || vM.x == 16u || vM.x == 25u ? 0.012 : 0.0; rough *= 1.0 - 0.45 * u.camF.w; if (vM.y != 2u) n = bump(n, vP, dot(t, vec3(0.3, 0.6, 0.1)), rough * smoothstep(15.0, 6.0, away));      // bark, stone and boards: relief out of the painted picture
    if (pc.size.w > 5.5 && vM.x == 6u && alb.b > alb.r * 15.0 && n.y > 0.8) { vec2 r = ripple(vP.xz * 2.6); alb *= 0.8 + 0.9 * caustic(vP.xz * 1.7 + r * 0.1); n = normalize(vec3(r.x * 0.22, 1.0, r.y * 0.22)); gloss = 0.8; }      // the water in the fountain
    float kind = floor(vK.w * 0.5 + 0.01); bool fades = vK.w - kind * 2.0 > 0.5;
    float turned = vM.y == 2u ? dot(normalize(vN), v) / max(away, 1e-4) : 1.0; if (fades) { a *= smoothstep(-0.50, -0.30, turned); if (a < 0.05) discard; }   // the leaves on the far side of a crown. The ones just behind its outline stay, they make it leafy
    float rim = 0.0; if (fades && u.who.w > 0.0) {   // whatever stands between the camera and the player gets a hole cut into it
        vec3 dir = -v / away; vec2 e = peepEdge(dir); float px = 2.0 * u.camU.w * length(peepAt()) / u.dof.w; if (turned < 0.0 && e.x < e.y) discard;   // inside the hole no leaf is seen from behind
        if (away < dot(peepAt(), dir)) {
            a *= clamp(e.x / px + 0.5, 0.0, 1.0); if (a < 0.05) discard; rim = clamp((e.y - e.x) / px + 0.5, 0.0, 1.0); if (rim > 0.99) { o = vec4(1.0, 1.0, 1.0, a); return; } } }
    float glow = 0.0; vec3 glowC = vec3(1.0, 0.74, 0.36); if (kind > 0.5 && kind < 19.5) {   // what the seasons and the weather do to scenery
        float out_ = 1.0 - island(vP), nz = vn(vP.xz * 1.9 + vP.y * 1.3); bool leaves = vM.x >= 5u && vM.x <= 7u;
        if (kind > 1.5 && kind < 17.5 && leaves) {
            bool fruit = kind > 9.5; float v = (fruit ? kind - 10.0 : kind - 2.0) / 7.0, g = dot(alb, vec3(0.21, 0.72, 0.07)); vec3 fall = mix(hue(0xffad5bu) * 0.95, hue(0xff725eu) * 0.62, smoothstep(0.25, 0.85, v + (nz - 0.5) * 0.5)); if (v < 0.2) fall = mix(fall, hue(0xffcf70u), 0.7);
            alb = mix(alb, fall * g * 1.25, u.seas.z * out_ * (0.75 + 0.25 * nz)); alb = mix(alb, alb * vec3(1.10, 1.10, 0.86), u.seas.x * out_ * 0.7);
            if (fruit) { float b = smoothstep(0.36, 0.60, vn(vL.xy * 5.0 + vL.z * 4.1) * 0.62 + vn(vL.zy * 9.0 + 3.0) * 0.38); vec3 bl = kind < 13.5 ? pal(0xffa7cfu) : pal(0xffe3e2u); alb = mix(alb, bl * (0.55 + g * 2.2), b * u.seas.x * out_ * 0.92); }
            alb = mix(alb, vec3(g) * vec3(1.05, 0.98, 0.78), u.seas.w * out_ * 0.45); }
        if (leaves && isAt(SWAMP)) { float g = dot(alb, vec3(0.21, 0.72, 0.07)); alb = mix(alb, g * mix(hue(0x188163u), hue(0xffcf70u), 0.55), 0.55) * 0.80; }      // tired leaves
        float up = smoothstep(0.35, 0.72, n.y + (nz - 0.5) * 0.45), sn = u.seas.w * out_ * up * smoothstep(0.25, 0.6, vAo + 0.15 * nz); if (vM.y == 2u) sn *= 0.85; alb = mix(alb, mix(vec3(1.0), pal(0xc5e8feu), 0.5) * 0.76, sn); gloss = mix(gloss, 0.12, sn);
        float wet = u.wx.z * (0.35 + 0.65 * vAo); alb *= 1.0 - 0.28 * wet * (1.0 - sn); gloss = max(gloss, wet * 0.42 * step(0.0, n.y + 0.4) * (leaves ? 0.4 : 1.0));
        if (vM.x == 24u) glow = 1.0; if (kind > 17.5 && kind < 18.5 && vL.y > 2.16 && vL.y < 2.49) glow = 1.6; if (kind > 18.5 && length(vL.xz - vec2(-0.713, 0.759)) < 0.118 && vL.y > 2.093 && vL.y < 2.352) glow = 1.6; }
    if (kind > 19.5 && vC.g > 0.5 && vC.r > 0.4 && vC.b < 0.45) { glow = 2.6; glowC = vec3(0.72, 1.0, 0.20); }
    vec3 c = lit(alb, n, vP, vAo, gloss, 0.32, shadow(vP + u.sun.xyz * (0.8 * max(vFace, 0.0)), n));
    // painted reflections. Polished metal and beetles take on the color of what they are made of, gems glow from inside, scales change color, glass only shows the edge
    v /= max(away, 1e-4); float nv = max(dot(n, v), 0.0), fr = pow(1.0 - nv, 3.0), sheen = smoothstep(0.35, 0.90, gloss); if (sheen > 0.0 && (kind < 19.5 || kind > 20.5)) {
        vec3 e = ball(n, v, (texture(fx, vec3(vL.xy * 1.3 + vL.z * 0.9, 0.0)).rg - 0.5) * 0.05); float day = mix(max(u.skyC.w, 0.15), 1.0, u.camF.w);
        if (vM.x == 22u) { vec2 q = vL.xy * 2.1 + vL.z * 1.3 + v.xz * 0.35; float in_ = texture(fx, vec3(q + vec2(u.cam.w * 0.010, 0.0), 1.0), 2.5).r * texture(fx, vec3(q.yx * 1.4 - v.zy * 0.3, 1.0), 2.0).g; c += alb * (in_ * 1.7 + 0.22) * day + e * (0.10 + 0.55 * fr); }
        else if (vM.x == 24u) c += e * (0.10 + 0.75 * fr);
        else if (vM.x == 20u) { vec3 rain = 0.5 + 0.5 * cos(6.2832 * (nv * 1.1 + vL.y * 0.7 + vec3(0.0, 0.33, 0.67))); c = mix(c, c * (0.72 + 0.62 * rain), 0.55) + e * alb * 0.35 + e * fr * 0.18; }
        else if (vM.x == 6u && gloss > 0.72) c = mix(c, (alb * 1.55 + 0.05) * e * 1.35 + alb * 0.12 * day, 0.48) + e * fr * 0.22;
        else c += e * (0.02 + 0.30 * fr) * sheen * (0.4 + 0.6 * vAo); }
    if (u.camF.w > 0.5 && n.y > 0.94 && vLn.y > 0.94 && vP.y < 2.0 && vM.x != 15u && vM.x != 16u && kind < 0.5 && pc.r0.w > 150.0 && pc.lo.w == 0.0 && vQ.y < 0.03) {      // the polished floor of the museum: high windows that are not there, painted once, bent a little by the unevenness of the floor
        vec3 r = reflect(-v, vec3(0, 1, 0)); vec2 q = (vP.xz + r.xz * (6.0 / max(r.y, 0.22)) + (texture(fx, vec3(vP.xz * 0.30, 0.0)).rg - 0.5) * 0.9) / vec2(9.0, 13.0); vec3 e = textureLod(fx, vec3(fract(q) * vec2(0.78, 0.30) + vec2(0.11, 0.18), 3.0), 1.5).rgb; c += e * e * u.mood.rgb * (0.04 + 0.52 * fr) * (0.30 + 0.70 * vAo); }
    if (pc.lo.w > 0.0) { float s = fract(dot(vP, u.camR.xyz) * 0.22 + dot(vP, u.camU.xyz) * 0.30 - u.cam.w * 0.34 + dot(vec3(pc.r0.w, pc.r1.w, pc.r2.w), vec3(0.37, 0.0, 0.53))), w = smoothstep(0.055, 0.0, abs(s - 0.5)) + 0.4 * smoothstep(0.02, 0.0, abs(s - 0.59)); c += (alb * 0.7 + 0.35) * w * pc.lo.w * mix(max(u.skyC.w, 0.5), 1.0, u.camF.w); }      // the streak of light
    if (kind > 20.5 && vC.g > 0.94 && vC.r > 0.44 && vC.r < 0.66 && vC.b > 0.58 && vC.b < 0.82) { float dark = u.sunC.w * (1.0 - u.camF.w), beat = 0.5 + 0.5 * sin(u.cam.w * 2.2 + dot(vL, vec3(3.0, 5.0, 4.0))); c = mix(c, pal(0x8affb1u) * vec3(0.55, 1.0, 0.75) * (1.05 + 0.25 * beat + 0.9 * dark), 0.62 + 0.30 * dark); }      // what the visitor brought along shines by itself
    if (kind < 19.5 || kind > 20.5) c += (alb + 0.1) * vK.x * mix(max(u.skyC.w, 0.45), 1.0, u.camF.w); if (glow > 0.0) c = mix(c, glowC * glow, u.sunC.w * (kind > 19.5 ? vK.x : 1.0) * (1.0 - u.camF.w) * 0.95); o = vec4(mix(tone(haze(c, vP)), vec3(1), rim), a);
}
