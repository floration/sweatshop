#version 450
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 ink; vec4 res; } U;
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec2 vUv;
layout(location = 2) in vec3 vNrm;
layout(location = 3) in vec3 vWorld;
layout(location = 4) flat in int vMat;      // 0 things, 1 ground, 2 sea, 3 sky, 4 lava, 5 as it is
layout(location = 0) out vec4 o;
float h2(vec2 p) { p = fract(p * vec2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return fract((p.x + p.y) * p.x); }
float n2(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3 - 2 * f); return mix(mix(h2(i), h2(i + vec2(1, 0)), f.x), mix(h2(i + vec2(0, 1)), h2(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { return n2(p) * 0.5 + n2(p * 2.1 + 7.0) * 0.3 + n2(p * 4.3 + 3.0) * 0.2; }
const vec3 L = normalize(vec3(0.55, 0.62, 0.42));
vec3 sky(vec3 d) {
    float up = max(d.y, 0.0);
    vec3 c = mix(U.fog.rgb, vec3(0.20, 0.47, 0.80), pow(min(up * 1.6, 1.0), 0.6));
    if (d.y > 0.02) { vec2 q = d.xz / (d.y + 0.12) * 1.3 + U.cam.w * 0.006; float k = smoothstep(0.52, 0.78, fbm(q)); c = mix(c, vec3(1.0, 0.98, 0.95), k * 0.8 * smoothstep(0.02, 0.2, d.y)); }
    float s = max(dot(d, L), 0.0);
    return c + vec3(1.0, 0.85, 0.6) * (pow(s, 900.0) * 1.5 + pow(s, 12.0) * 0.12);
}
void main() {
    vec3 to = vWorld - U.cam.xyz; float dist = length(to); vec3 d = to / max(dist, 1e-4);
    if (vMat == 3) { o = vec4(sky(d), 1); return; }
    if (vMat == 5) { o = vec4(vCol, 1); return; }
    vec3 n = normalize(vNrm + vec3(0, 1e-5, 0)), c = vCol; float t = U.cam.w;
    if (vMat == 2) {
        vec2 p = vWorld.xz; float e = 0.15, near = exp(-dist * 0.012);
        float a = fbm(p * 0.35 + t * 0.25), bx = fbm((p + vec2(e, 0)) * 0.35 + t * 0.25), bz = fbm((p + vec2(0, e)) * 0.35 + t * 0.25);
        n = normalize(vec3((a - bx) * 1.6 * near, 1, (a - bz) * 1.6 * near));
        float r = length(p); c = mix(vec3(0.16, 0.66, 0.66), vec3(0.03, 0.24, 0.42), smoothstep(78.0, 135.0, r + a * 14.0));
        float f = pow(1.0 - max(dot(-d, n), 0.0), 4.0); vec3 rd = reflect(d, n); rd.y = abs(rd.y);
        c = mix(c * 0.9, sky(rd), 0.08 + 0.6 * f);
        c += vec3(0.8) * smoothstep(0.60, 0.72, fbm(p * 1.1 - t * 0.2)) * (1.0 - smoothstep(74.0, 94.0, r)) * 0.35;
    } else if (vMat == 4) {
        float a = fbm(vWorld.xz * 0.8 + t * 0.08), k = abs(a - 0.5) * 2.0; c = mix(vec3(1.5, 0.75, 0.15), vec3(0.18, 0.04, 0.03), smoothstep(0.05, 0.35, k));
    } else {
        if (vMat == 1) {
            vec3 q = vWorld; float w = abs(n.y) > 0.6 ? 0.0 : 1.0; vec2 p = mix(q.xz, vec2(q.x + q.z, q.y * 2.0), w);
            c *= 0.72 + 0.34 * fbm(p * 1.3) + 0.24 * n2(p * 9.0) * exp(-dist * 0.03);
        } else if (dot(n, d) > 0.0) n = -n;
        float s = max(dot(n, L), 0.0), back = vMat == 0 ? 0.12 : 0.0;
        c *= vec3(1.12, 1.03, 0.86) * (s * 0.85 + back) + mix(vec3(0.24, 0.22, 0.19), vec3(0.38, 0.46, 0.55), n.y * 0.5 + 0.5);
    }
    o = vec4(mix(U.fog.rgb, c, exp(-dist * U.fog.w)), 1);
}
