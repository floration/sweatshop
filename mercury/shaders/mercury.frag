#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Liquid metal: a mirror tinted by its dye. Frozen metal: the same mirror under frost.
layout(location = 0) centroid in vec3 p; layout(location = 1) centroid in vec3 n0; layout(location = 2) centroid in vec4 c; layout(location = 3) flat in uint m;
layout(location = 0) out vec4 o;
void main() {
    vec3 v = normalize(p - u.cam.xyz), n = normalize(n0); if (dot(n, v) > 0) n = normalize(n - v * dot(n, v) * 1.02); float ice = smoothstep(0.35, 0.65, c.a), time = u.misc.x; vec3 tint = c.rgb;
    float fr = 0; if (ice > 0) { vec2 q = p.xz * 9 + p.y * 7; float a = noise(q * 1.7), b = noise(q * 1.7 + 31), v1 = pow(1 - abs(2 * noise(q * 0.8 + 7) - 1), 6), v2 = pow(1 - abs(2 * noise(q * 2.3 + 3) - 1), 8); fr = clamp(0.35 + 0.5 * v1 + 0.45 * v2, 0, 1) * ice; n = normalize(n + (vec3(a, 0.5, b) - 0.5) * 0.35 * ice); }
    vec3 r = reflect(v, n), ro = p + n * 0.02; Hit h = trace(ro, r, 20, true); vec3 rc = shadeHit(ro, r, h, 0.35 * ice);
    float f = pow(1 - clamp(-dot(v, n), 0, 1), 5); vec3 F = tint + (1 - tint) * f; vec3 col = rc * F * 1.12 + tint * 0.018;
    float sh = dot(n, u.sun.xyz) > 0 && trace(ro + n * 0.02, u.sun.xyz, 5, true).kind == 0 ? 1 : 0; col += vec3(1, .97, .92) * pow(max(dot(r, u.sun.xyz), 0), mix(900, 60, ice)) * mix(14, 1.2, ice) * sh;
    if (ice > 0) { float ao = clamp(0.5 + 0.5 * n.y, 0, 1); vec3 fc = light(p, n, mix(vec3(0.62, 0.78, 0.88), tint * 0.75 + 0.12, 0.55), sh * 0.8 + 0.2, ao); fc += vec3(.3, .75, 1) * pow(1 - clamp(-dot(v, n), 0, 1), 3) * 0.55; float sp = step(0.985, hash(floor(p.xz * 46) + floor(p.y * 46) * 17)) * (0.5 + 0.5 * sin(time * 3 + p.x * 40)); col = mix(col, fc, 0.35 * ice + 0.45 * fr) + sp * 2.5 * ice; }
    if (min(tint.r, min(tint.g, tint.b)) > 0.97) { vec3 ir = 0.5 + 0.5 * cos(6.28 * (vec3(0, .33, .67) + dot(n, vec3(.7, .5, .9)) * 1.1 + time * 0.12)); col = col * mix(vec3(1), ir * 1.5, 0.35) + ir * 0.16 + 0.10; }   // white glows with every color at once
    o = vec4(col, 1);
}
