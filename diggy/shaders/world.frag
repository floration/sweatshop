#version 450
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 ink; vec4 res; } U;
layout(set = 0, binding = 0) uniform LU { mat4 sh[2]; vec4 sun; } G;
layout(set = 0, binding = 1) uniform sampler2DArrayShadow shadowMap;
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec2 vUv;       // ground: x solid rock, y loose stones
layout(location = 2) in vec4 vNrm;      // ground: w grass
layout(location = 3) in vec3 vWorld;
layout(location = 4) flat in int vMat;      // 0 things, 1 ground, 2 sea, 3 sky, 4 lava, 5 as it is, 6 leaves
layout(location = 0) out vec4 o;
float h2(vec2 p) { uvec2 q = uvec2(ivec2(p)) * uvec2(1597334673u, 3812015801u); uint n = (q.x ^ q.y) * 1597334673u; n = (n ^ (n >> 15)) * 2246822519u; return float(n >> 8) * (1.0 / 16777216.0); }      // whole numbers only: float hashes round differently on either side of a line and leave ticks on the ground
float n2(vec2 q) { precise vec2 p = q; precise vec2 i = floor(p), f = clamp(p - i, 0.0, 1.0); f = f * f * (3 - 2 * f); return mix(mix(h2(i), h2(i + vec2(1, 0)), f.x), mix(h2(i + vec2(0, 1)), h2(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { return n2(p) * 0.5 + n2(p * 2.1 + 7.0) * 0.3 + n2(p * 4.3 + 3.0) * 0.2; }
vec2 stones(vec2 q0) {      // x: height of the stone here, y: which one
    precise vec2 p = q0; precise vec2 i = floor(p), f = clamp(p - i, 0.0, 1.0); float a = 9.0, b = 9.0, k = 0.0; for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { vec2 c = vec2(x, y), q = c + 0.15 + 0.7 * vec2(h2(i + c), h2(i + c + 57.0)) - f; float d = dot(q, q); if (d < a) { b = a; a = d; k = h2(i + c + 11.0); } else b = min(b, d); } return vec2(smoothstep(0.0, 0.45, sqrt(b) - sqrt(a)), k);
}
float relief(vec3 w, bool wall, float rock, float loose, float close) {      // the small bumps the ground mesh does not have
    vec2 p = wall ? vec2(w.x * 0.8 + w.z * 0.6, w.y) : w.xz; float b = fbm(p * 5.0) * 0.035;
    if (close > 0.0) b += (n2(p * 27.0) * 0.012 + n2(p * 61.0) * 0.005) * close;
    if (rock > 0.01) { float y = w.y + 1.6 * n2(w.xz * 0.12); b += rock * (0.12 * (n2(vec2(y * 1.7, 3.0)) * 0.6 + n2(vec2(y * 6.0, 9.0)) * 0.4) + 0.12 * (smoothstep(0.03, 0.10, abs(n2(p * 0.9 + 40.0) - 0.5)) * 0.35 + 0.65)); }
    if (loose > 0.01) b = mix(b, stones(p * 2.3).x * 0.10 + stones(p * 6.5 + 9.0).x * 0.03, loose); return b;
}
vec3 sky(vec3 d) {
    float up = max(d.y, 0.0); vec3 c = mix(U.fog.rgb, vec3(0.16, 0.40, 0.74), pow(min(up * 1.6, 1.0), 0.6));
    if (d.y > 0.02) { vec2 q = d.xz / (d.y + 0.12) * 1.3 + U.cam.w * 0.006; float k = smoothstep(0.52, 0.80, fbm(q) + 0.06 * n2(q * 11.0)); c = mix(c, vec3(1.0, 0.98, 0.95), k * 0.85 * smoothstep(0.02, 0.2, d.y)); }
    float s = max(dot(d, G.sun.xyz), 0.0); return c + vec3(1.0, 0.85, 0.6) * (pow(s, 900.0) * 1.5 + pow(s, 12.0) * 0.14);
}
const vec2 P[8] = vec2[8](vec2(-0.33, -0.94), vec2(0.71, -0.62), vec2(-0.87, 0.10), vec2(0.21, -0.18), vec2(0.95, 0.25), vec2(-0.41, 0.72), vec2(0.32, 0.88), vec2(-0.25, 0.22));
float shade(vec3 w, vec3 n) {      // 1 in the sun
    float t = h2(gl_FragCoord.xy) * 6.283; mat2 m = mat2(cos(t), sin(t), -sin(t), cos(t));
    for (int c = 0; c < 2; c++) {
        vec3 q = (G.sh[c] * vec4(w + n * (c == 0 ? 0.035 : 0.22), 1.0)).xyz; vec2 uv = q.xy * 0.5 + 0.5, e = abs(q.xy); float edge = max(e.x, e.y); if (edge > 0.98) continue;
        float s = 0.0, r = (c == 0 ? 1.6 : 1.3) / 2048.0; for (int i = 0; i < 8; i++) s += texture(shadowMap, vec4(uv + m * P[i] * r, float(c), q.z)); s *= 0.125; return c == 1 ? mix(s, 1.0, smoothstep(0.85, 0.98, edge)) : s;
    }
    return 1.0;
}
void main() {
    vec3 to = vWorld - U.cam.xyz; float dist = length(to); vec3 d = to / max(dist, 1e-4), L = G.sun.xyz;
    if (vMat == 3) { o = vec4(sky(d), 1); return; }
    if (vMat == 5) { o = vec4(vCol, 1); return; }
    if (vMat == 1 && dot(vWorld.xz, vWorld.xz) < 2.25) discard;      // the hole
    vec3 n = normalize(vNrm.xyz + vec3(0, 1e-5, 0)), c = vCol; float t = U.cam.w;
    if (vMat == 2) {
        vec2 p = vWorld.xz; float e = 0.15, near = exp(-dist * 0.012), a = fbm(p * 0.35 + t * 0.25), bx = fbm((p + vec2(e, 0)) * 0.35 + t * 0.25), bz = fbm((p + vec2(0, e)) * 0.35 + t * 0.25);
        n = normalize(vec3((a - bx) * 1.6 * near, 1, (a - bz) * 1.6 * near)); float r = length(p); c = mix(vec3(0.16, 0.62, 0.62), vec3(0.03, 0.22, 0.40), smoothstep(215.0, 330.0, r + a * 30.0));
        float f = pow(1.0 - max(dot(-d, n), 0.0), 4.0); vec3 rd = reflect(d, n); rd.y = abs(rd.y); c = mix(c * 0.9, sky(rd), 0.08 + 0.6 * f);
        c += vec3(0.8) * smoothstep(0.60, 0.72, fbm(p * 1.1 - t * 0.2)) * (1.0 - smoothstep(225.0, 262.0, r)) * 0.3;
    } else if (vMat == 4) {
        float a = fbm(vWorld.xz * 0.3 + t * 0.05) , k = abs(a - 0.5) * 2.0; c = mix(vec3(1.5, 0.75, 0.15), vec3(0.18, 0.04, 0.03), smoothstep(0.03, 0.28, k));
    } else {
        vec3 flatN = n; float gloss = 0.0, thru = 0.0;
        if (vMat == 1) {
            float w = smoothstep(0.70, 0.55, n.y), near = exp(-dist * 0.03); vec2 pa = vWorld.xz, pb = vec2(vWorld.x * 0.8 + vWorld.z * 0.6, vWorld.y); vec2 p = w > 0.5 ? pb : pa;
            float big = fbm(p * 0.45), fine = fbm(p * 5.0), rock = clamp(vUv.x, 0.0, 1.0), loose = clamp(vUv.y, 0.0, 1.0), grass = clamp(vNrm.w, 0.0, 1.0), close = clamp(1.0 - dist / 9.0, 0.0, 1.0);
            c *= 0.78 + 0.22 * big + 0.24 * fine * (0.4 + 0.6 * near); if (close > 0.0) c *= 1.0 + close * (0.34 * (n2(p * 27.0) - 0.5) + 0.22 * (n2(p * 61.0) - 0.5));
            if (rock > 0.01) { float y = vWorld.y + 1.6 * n2(vWorld.xz * 0.12), band = n2(vec2(y * 1.7, 3.0)) * 0.6 + n2(vec2(y * 6.0, 9.0)) * 0.4, crack = smoothstep(0.03, 0.10, abs(n2(p * 0.9 + 40.0) - 0.5)) * 0.35 + 0.65; c *= mix(1.0, (0.70 + 0.55 * band) * mix(1.0, crack, near + 0.2), rock); }
            if (loose > 0.01) { vec2 s = stones(p * 2.3), s2 = stones(p * 6.5 + 9.0); float see = clamp(1.15 - dist / 45.0, 0.0, 1.0), k = mix(0.75, 0.55 + 0.35 * s.x + 0.3 * s2.x * (1.0 - s.x), see) * (0.78 + 0.45 * mix(0.5, s.y, see)); c *= mix(1.0, k, loose); }
            if (grass > 0.01) { float b = n2(p * vec2(16.0, 19.0)) * n2(p * 7.0 + 5.0); c *= mix(1.0, 0.72 + 0.95 * b, grass * near); }
            if (dist < 40.0) { bool wall = w > 0.5; float e = 0.006 + dist * 0.002, h0 = relief(vWorld, wall, rock, loose, close); vec3 a = normalize(cross(n, vec3(0.0, 0.0, 1.0))), b = cross(a, n), g = (a * (relief(vWorld + a * e, wall, rock, loose, close) - h0) + b * (relief(vWorld + b * e, wall, rock, loose, close) - h0)) / e; g *= min(1.0, 0.7 / max(length(g), 1e-6)) * (1.0 - dist / 40.0); n = normalize(n - g); }
            if (vWorld.y < 0.35) { c *= 0.70 + 0.30 * smoothstep(0.0, 0.35, vWorld.y); gloss = 0.10; }
        } else if (vMat == 6) { if (dot(n, d) > 0.35) n = -n; thru = 1.0; }
        else { if (dot(n, d) > 0.0) n = -n; flatN = n; gloss = vUv.x > 0.5 ? 0.02 : 0.16; }
        float s = max(dot(n, L), 0.0), lit = shade(vWorld, flatN); if (thru > 0.0) s = max(dot(n, L) * 0.65 + 0.35, 0.0) * 0.85 + pow(max(dot(d, L), 0.0), 3.0) * 0.7;
        vec3 a = pow(max(c, vec3(0.0)), vec3(2.2)), skyL = mix(vec3(0.20, 0.17, 0.12), vec3(0.36, 0.48, 0.66), n.y * 0.5 + 0.5);
        vec3 x = a * (vec3(1.0, 0.89, 0.70) * 3.1 * s * lit + skyL * 1.05); x += vec3(1.0, 0.92, 0.78) * gloss * lit * pow(max(dot(reflect(d, n), L), 0.0), 26.0) * 2.0;
        x *= 0.74; x = x * (2.51 * x + 0.03) / (x * (2.43 * x + 0.59) + 0.14); c = pow(clamp(x, 0.0, 1.0), vec3(1.0 / 2.2)); c = mix(vec3(dot(c, vec3(0.30, 0.59, 0.11))), c, 0.76);
    }
    o = vec4(mix(U.fog.rgb + vec3(0.10, 0.06, 0.0) * pow(max(dot(d, L), 0.0), 6.0), c, exp(-dist * U.fog.w)), 1);
}
