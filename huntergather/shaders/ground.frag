#version 450
#include "common.glsl"
layout(location = 0) in vec3 vP; layout(location = 1) in vec3 vN; layout(location = 2) in vec4 vF;
layout(location = 0) out vec4 o;
vec3 T(int l, float s) { return texture(tex, vec3(vP.x / s, vP.z / s, float(l))).rgb; }
float S(float a, float b, float x) { return smoothstep(0.0, 1.0, (x - a) / (b - a)); }
void main() {
    vec3 g = T(L_GRASS, 3.1); float lu = dot(g, vec3(0.21, 0.72, 0.07)), wob = (lu - 0.22) * -1.1, nz = fb(vP.xz * 0.55), y = vP.y; g *= nz * 0.9 + 0.58; g = mix(g, T(L_GRASS, 7.3) * 1.05, 0.25);
    vec3 s = T(L_SAND, 2.1); s = mix(s, vec3(0.43, 0.25, 0.09), S(-0.14, -0.27, y)); float lap = y + (nz - 0.5) * 0.12 + 0.018 * sin(u.cam.w * 0.9 + vP.x * 0.35); s = mix(s, vec3(0.90, 0.96, 0.90), S(-0.325, -0.30, lap) * S(-0.245, -0.275, lap) * 0.9);
    vec3 c = mix(g, T(L_PATH, 2.3), S(-0.03, 0.06, vF.x + wob)); c = mix(c, s, S(-0.03, 0.06, vF.y + wob)); c = mix(c, T(L_SOIL, 1.3), S(-0.03, 0.06, vF.z + wob));
    float e = S(-0.16, -0.02, vF.x + wob) * S(0.03, -0.02, vF.x + wob); c *= 1.0 - 0.28 * e; e = S(-0.16, -0.02, vF.y + wob) * S(0.03, -0.02, vF.y + wob); c *= 1.0 - 0.2 * e;
    vec3 n = normalize(vN); o = vec4(tone(haze(lit(c, n, vP, vF.w, 0.0, 0.0, shadow(vP, n)), vP)), 1);
}
