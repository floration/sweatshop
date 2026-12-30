#version 450
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 ink; vec4 res; } U;
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec2 vUv;
layout(location = 2) in vec4 vNrm;      // x: a number of its own, w: how thick
layout(location = 3) in vec3 vWorld;
layout(location = 4) flat in int vMat;      // 1: fire
layout(location = 0) out vec4 o;
float h2(vec2 p) { p = fract(p * vec2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return fract((p.x + p.y) * p.x); }
float n2(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3 - 2 * f); return mix(mix(h2(i), h2(i + vec2(1, 0)), f.x), mix(h2(i + vec2(0, 1)), h2(i + vec2(1, 1)), f.x), f.y); }
void main() {
    float r = length(vUv); vec2 p = vUv * 2.2 + vNrm.x * 60.0; float n = n2(p) * 0.55 + n2(p * 2.3) * 0.3 + n2(p * 5.1) * 0.15;
    float a = smoothstep(1.0, 0.35, r + (n - 0.5) * 0.9) * vNrm.w; if (a < 0.004 || r > 1.0) discard;
    vec3 c = vCol; if (vMat == 1) c = mix(vec3(1.0, 0.35, 0.06), vec3(1.0, 0.95, 0.7), smoothstep(0.45, 0.75, n + 0.25 - r * 0.4)); else c *= 0.72 + 0.35 * n + 0.22 * (vUv.x * 0.5 + vUv.y * 0.8);
    o = vec4(mix(U.fog.rgb, c, exp(-length(vWorld - U.cam.xyz) * U.fog.w)), a);
}
