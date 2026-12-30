#version 450
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 ink; vec4 res; } U;
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec2 vUv;       // ground: x solid rock, y loose stones
layout(location = 2) in vec4 vNrm;      // ground: w grass
layout(location = 3) in vec3 vWorld;
layout(location = 4) flat in int vMat;      // 0 things, 1 ground, 2 sea, 3 sky, 4 lava, 5 as it is
layout(location = 0) out vec4 o;
float h2(vec2 p) { p = fract(p * vec2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return fract((p.x + p.y) * p.x); }
float n2(vec2 q) { precise vec2 p = q; precise vec2 i = floor(p), f = clamp(p - i, 0.0, 1.0); f = f * f * (3 - 2 * f); return mix(mix(h2(i), h2(i + vec2(1, 0)), f.x), mix(h2(i + vec2(0, 1)), h2(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { return n2(p) * 0.5 + n2(p * 2.1 + 7.0) * 0.3 + n2(p * 4.3 + 3.0) * 0.2; }
vec2 stones(vec2 q0) {      // x: height of the stone here, y: which one
    precise vec2 p = q0; precise vec2 i = floor(p), f = clamp(p - i, 0.0, 1.0); float a = 9.0, b = 9.0, k = 0.0; for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { vec2 c = vec2(x, y), q = c + 0.15 + 0.7 * vec2(h2(i + c), h2(i + c + 57.0)) - f; float d = dot(q, q); if (d < a) { b = a; a = d; k = h2(i + c + 11.0); } else b = min(b, d); } return vec2(smoothstep(0.0, 0.45, sqrt(b) - sqrt(a)), k);
}
float relief(vec3 w, bool wall, float rock, float loose) {      // the small bumps the ground mesh does not have
    vec2 p = wall ? vec2(w.x * 0.8 + w.z * 0.6, w.y) : w.xz; float b = fbm(p * 5.0) * 0.05;
    if (rock > 0.01) { float y = w.y + 1.6 * n2(w.xz * 0.12); b += rock * (0.12 * (n2(vec2(y * 1.7, 3.0)) * 0.6 + n2(vec2(y * 6.0, 9.0)) * 0.4) + 0.12 * (smoothstep(0.03, 0.10, abs(n2(p * 0.9 + 40.0) - 0.5)) * 0.35 + 0.65)); }
    if (loose > 0.01) b = mix(b, stones(p * 2.3).x * 0.13 + stones(p * 6.5 + 9.0).x * 0.03, loose); return b;
}
const vec3 L = normalize(vec3(0.55, 0.62, 0.42));
vec3 sky(vec3 d) {
    float up = max(d.y, 0.0); vec3 c = mix(U.fog.rgb, vec3(0.20, 0.47, 0.80), pow(min(up * 1.6, 1.0), 0.6));
    if (d.y > 0.02) { vec2 q = d.xz / (d.y + 0.12) * 1.3 + U.cam.w * 0.006; float k = smoothstep(0.52, 0.78, fbm(q)); c = mix(c, vec3(1.0, 0.98, 0.95), k * 0.8 * smoothstep(0.02, 0.2, d.y)); }
    float s = max(dot(d, L), 0.0); return c + vec3(1.0, 0.85, 0.6) * (pow(s, 900.0) * 1.5 + pow(s, 12.0) * 0.12);
}
void main() {
    vec3 to = vWorld - U.cam.xyz; float dist = length(to); vec3 d = to / max(dist, 1e-4);
    if (vMat == 3) { o = vec4(sky(d), 1); return; }
    if (vMat == 5) { o = vec4(vCol, 1); return; }
    if (vMat == 1 && dot(vWorld.xz, vWorld.xz) < 2.25) discard;      // the hole
    vec3 n = normalize(vNrm.xyz + vec3(0, 1e-5, 0)), c = vCol; float t = U.cam.w;
    if (vMat == 2) {
        vec2 p = vWorld.xz; float e = 0.15, near = exp(-dist * 0.012), a = fbm(p * 0.35 + t * 0.25), bx = fbm((p + vec2(e, 0)) * 0.35 + t * 0.25), bz = fbm((p + vec2(0, e)) * 0.35 + t * 0.25);
        n = normalize(vec3((a - bx) * 1.6 * near, 1, (a - bz) * 1.6 * near)); float r = length(p); c = mix(vec3(0.16, 0.66, 0.66), vec3(0.03, 0.24, 0.42), smoothstep(215.0, 330.0, r + a * 30.0));
        float f = pow(1.0 - max(dot(-d, n), 0.0), 4.0); vec3 rd = reflect(d, n); rd.y = abs(rd.y); c = mix(c * 0.9, sky(rd), 0.08 + 0.6 * f);
        c += vec3(0.8) * smoothstep(0.60, 0.72, fbm(p * 1.1 - t * 0.2)) * (1.0 - smoothstep(225.0, 262.0, r)) * 0.3;
    } else if (vMat == 4) {
        float a = fbm(vWorld.xz * 0.3 + t * 0.05) , k = abs(a - 0.5) * 2.0; c = mix(vec3(1.5, 0.75, 0.15), vec3(0.18, 0.04, 0.03), smoothstep(0.03, 0.28, k));
    } else {
        if (vMat == 1) {
            float w = smoothstep(0.70, 0.55, n.y), near = exp(-dist * 0.03); vec2 pa = vWorld.xz, pb = vec2(vWorld.x * 0.8 + vWorld.z * 0.6, vWorld.y); vec2 p = w > 0.5 ? pb : pa;
            float big = fbm(p * 0.45), fine = fbm(p * 5.0), rock = clamp(vUv.x, 0.0, 1.0), loose = clamp(vUv.y, 0.0, 1.0), grass = clamp(vNrm.w, 0.0, 1.0);
            c *= 0.78 + 0.22 * big + 0.24 * fine * (0.4 + 0.6 * near);            if (rock > 0.01) { float y = vWorld.y + 1.6 * n2(vWorld.xz * 0.12), band = n2(vec2(y * 1.7, 3.0)) * 0.6 + n2(vec2(y * 6.0, 9.0)) * 0.4, crack = smoothstep(0.03, 0.10, abs(n2(p * 0.9 + 40.0) - 0.5)) * 0.35 + 0.65; c *= mix(1.0, (0.70 + 0.55 * band) * mix(1.0, crack, near + 0.2), rock); }
            if (loose > 0.01) { vec2 s = stones(p * 2.3), s2 = stones(p * 6.5 + 9.0); float k = mix(0.75, 0.55 + 0.35 * s.x + 0.3 * s2.x * (1.0 - s.x), clamp(1.15 - dist / 45.0, 0.0, 1.0)) * (0.78 + 0.45 * s.y); c *= mix(1.0, k, loose); }
            if (grass > 0.01) { float b = n2(p * vec2(16.0, 19.0)) * n2(p * 7.0 + 5.0); c *= mix(1.0, 0.72 + 0.95 * b, grass * near); }
            if (dist < 40.0) { bool wall = w > 0.5; float e = 0.012 + dist * 0.002, h0 = relief(vWorld, wall, rock, loose); vec3 a = normalize(cross(n, vec3(0.0, 0.0, 1.0))), b = cross(a, n), g = (a * (relief(vWorld + a * e, wall, rock, loose) - h0) + b * (relief(vWorld + b * e, wall, rock, loose) - h0)) / e; g *= min(1.0, 0.8 / max(length(g), 1e-6)) * (1.0 - dist / 40.0); n = normalize(n - g); }
            if (vWorld.y < 0.35) c *= 0.75 + 0.25 * smoothstep(0.0, 0.35, vWorld.y);
        } else if (dot(n, d) > 0.0) n = -n;
        float s = max(dot(n, L), 0.0), back = vMat == 0 ? 0.12 : 0.0;
        c *= vec3(1.12, 1.03, 0.86) * (s * 0.85 + back) + mix(vec3(0.24, 0.22, 0.19), vec3(0.38, 0.46, 0.55), n.y * 0.5 + 0.5);
    }
    o = vec4(mix(U.fog.rgb, c, exp(-dist * U.fog.w)), 1);
}
