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
    if (vK.w > 0.0) {   // whatever stands between the camera and the player thins out
        vec3 d = u.who.xyz + vec3(0, 1.0, 0) - u.cam.xyz, w = vP - u.cam.xyz; float L = length(d); d /= L; float k = dot(w, d), r = length(w - d * k); float f = smoothstep(0.75, 1.7, r + max(0.0, k - L + 1.4) * 2.0); vec2 q = floor(gl_FragCoord.xy); float by = fract(dot(q, vec2(0.5, 0.25)) + fract(q.y * 0.5) * 0.5); f = max(f, 0.22 * (1.0 - u.camF.w)); if (f < by + 0.02 && f < 0.99) discard; }
    vec3 c = lit(alb, n, vP, vAo, gloss, 0.32, shadow(vP, n)); c += (alb + 0.1) * vK.x; o = vec4(tone(haze(c, vP)), a);
}
