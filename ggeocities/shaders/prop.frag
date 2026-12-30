#version 450
// The materials of the props. Numbers as in PROP_MATS of src/ggs/props.h
layout(set = 0, binding = 0) uniform Frame {
    vec2 res; float time; float frame;
    vec3 camPos; float aspect;
    vec3 camRight; float pxSize;
    vec3 camUp; float tanHalf;
    vec3 camFwd; float zA;
    vec3 sunDir; float zB;
};
layout(set = 0, binding = 1) uniform Look { vec4 a, b, c, e; }; // color + roughness, second color + metal, glow + pattern size + material + chosen, stage
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec3 vW;
layout(location = 3) in vec2 vUv;
layout(location = 4) in vec3 vO;
layout(location = 0) out vec4 oColor;
layout(location = 1) out vec4 oDist;

float h31(vec3 p) { uvec3 q = uvec3(ivec3(floor(p))); uint x = (q.x * 1597334677u) ^ (q.y * 3812015801u) ^ (q.z * 2798796415u); x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; return float(x >> 8) / 16777216.0; }
float n3(vec3 p) {
    vec3 i = floor(p), f = p - i, u = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(h31(i), h31(i + vec3(1, 0, 0)), u.x), mix(h31(i + vec3(0, 1, 0)), h31(i + vec3(1, 1, 0)), u.x), u.y),
               mix(mix(h31(i + vec3(0, 0, 1)), h31(i + vec3(1, 0, 1)), u.x), mix(h31(i + vec3(0, 1, 1)), h31(i + vec3(1, 1, 1)), u.x), u.y), u.z);
}
float fbm(vec3 p) { float s = 0.0, k = 0.5; for (int i = 0; i < 5; i++) { s += k * n3(p); p = p.yzx * 2.03 + 3.7; k *= 0.5; } return s; }
vec3 hue(float h) { return clamp(abs(fract(h + vec3(0.0, 0.667, 0.333)) * 6.0 - 3.0) - 1.0, 0.0, 1.0); }
vec3 lin(vec3 x) { return pow(max(x, 0.0), vec3(2.2)); }
// what a mirror sees: the checker floor when that stage is up, otherwise a studio with a window
vec3 world(vec3 o, vec3 d, float r) {
    float s = max(dot(d, sunDir), 0.0);
    if (e.x > 5.5) {
        vec3 c = mix(vec3(0.72, 0.84, 0.95), vec3(0.09, 0.2, 0.55), pow(clamp(d.y, 0.0, 1.0), 0.6));
        if (d.y < 0.0 && o.y > -1.0) {
            float t = (o.y + 1.0) / -d.y;
            vec2 q = o.xz + d.xz * t;
            float k = mod(floor(q.x) + floor(q.y), 2.0), far = exp(-t * 0.05);
            c = mix(vec3(0.72, 0.84, 0.95), mix(vec3(0.02), vec3(0.86), mix(0.5, k, far * (1.0 - r * 0.8))), exp(-t * 0.04));
        } else if (d.y < 0.0) c = vec3(0.3);
        return c + vec3(1.0, 0.95, 0.85) * 3.0 * pow(s, mix(900.0, 12.0, sqrt(r))) * (1.0 - r * 0.7);
    }
    vec3 c = mix(vec3(0.05, 0.05, 0.06), vec3(0.4, 0.48, 0.6), smoothstep(-0.2 - r, 0.35 + r, d.y));
    c += vec3(0.5, 0.55, 0.62) * (1.0 - smoothstep(0.0, 0.05 + r * 0.6, abs(d.y - 0.06))) * (1.0 - r) * 0.7;
    vec3 w = normalize(vec3(-0.6, 0.55, 0.6)), x = normalize(cross(w, vec3(0, 1, 0))), y = cross(x, w);
    vec2 q = abs(vec2(dot(d, x), dot(d, y)));
    float g = 0.02 + r * 0.6;
    if (dot(d, w) > 0.0) c += vec3(1.6, 1.55, 1.45) * (1.0 - smoothstep(0.32 - g, 0.32 + g, q.x)) * (1.0 - smoothstep(0.42 - g, 0.42 + g, q.y)) * (1.0 - 0.75 * r) * (0.55 + 0.45 * step(0.02, min(q.x, q.y)));
    return c;
}
float line(float x, float w) { float f = abs(fract(x - 0.5) - 0.5), k = fwidth(x); return 1.0 - smoothstep(w, w + k * 1.5, f); }
vec2 flatUv(vec3 p, vec3 n) { n = abs(n); return n.x > n.y && n.x > n.z ? p.zy : n.y > n.z ? p.xz : p.xy; }

void main() {
    vec3 V = normalize(camPos - vW), N = normalize(vN);
    if (dot(N, V) < 0.0) N = -N;
    int m = int(c.z + 0.5);
    float sc = 1.0 / max(c.y, 0.05), rough = clamp(a.w, 0.03, 1.0), metal = clamp(b.w, 0.0, 1.0), see = 1.0;
    vec3 A = lin(a.rgb), B = lin(b.rgb), col = A, add = vec3(0.0), p = vP * sc * 3.0, R = reflect(-V, N);
    float nv = clamp(dot(N, V), 0.0, 1.0);
    vec2 q = flatUv(vP, vO) * sc;
    if (m == 1) { metal = 1.0; col = mix(vec3(0.96), A, 0.25); rough = min(rough, 0.12); }
    else if (m == 2) {
        vec3 T = refract(-V, N, 0.7);
        float f = 0.06 + 0.94 * pow(1.0 - nv, 4.0);
        oColor = vec4(mix(world(vW, normalize(T), 0.05) * mix(vec3(1.0), A, 0.55), world(vW, R, 0.03), f) + A * c.x, 1.0);
        oColor.rgb += pow(max(dot(N, normalize(sunDir + V)), 0.0), 400.0) * 3.0;
        oColor.rgb = pow(clamp(oColor.rgb, 0.0, 1.0), vec3(1.0 / 2.2));
        oDist = vec4(length(camPos - vW));
        return;
    }
    else if (m == 3) { vec2 k = floor(q * 4.0 + 0.001); col = mod(k.x + k.y, 2.0) < 0.5 ? A : B; }
    else if (m == 4) col = mix(A, B, smoothstep(-0.08, 0.08, sin((vP.x + vP.y) * sc * 11.0)));
    else if (m == 5) { vec2 k = fract(q * 4.0) - 0.5; float d = length(k), w = fwidth(d); col = mix(B, A, smoothstep(0.3 - w, 0.3 + w, d)); }
    else if (m == 6) { float v = abs(sin(p.x * 1.4 + p.y * 0.6 + fbm(p * 1.2) * 7.0)); col = mix(A, B, pow(v, 0.35)); rough = min(rough, 0.2); }
    else if (m == 7) { float r = length(p.xz + vec2(fbm(p * 0.6), fbm(p.zxy * 0.6)) * 0.9) * 5.0; col = mix(A, A * 0.35 + B * 0.1, smoothstep(0.2, 0.95, fract(r)) * 0.8) * (0.8 + 0.4 * n3(p * vec3(30, 2, 30))); }
    else if (m == 8) {
        vec2 k = q * vec2(3.0, 6.0); k.x += 0.5 * mod(floor(k.y), 2.0);
        vec2 f = abs(fract(k) - 0.5), w = fwidth(k); float j = max(smoothstep(0.46 - w.x, 0.46 + w.x, f.x), smoothstep(0.42 - w.y, 0.42 + w.y, f.y));
        col = mix(A * (0.6 + 0.7 * h31(vec3(floor(k), 1.0))) * (0.8 + 0.4 * n3(p * 14.0)), B, j); rough = 0.85;
    }
    else if (m == 9) {
        float l = max(line(vUv.x * 16.0 * sc, 0.02), line(vUv.y * 12.0 * sc, 0.02));
        if (l < 0.05) discard;
        oColor = vec4(a.rgb * (0.55 + 0.45 * nv) * (1.0 + c.x), 1.0); oDist = vec4(length(camPos - vW)); return;
    }
    else if (m == 10) col = lin(hue(vP.y * 0.35 * sc + vP.x * 0.2 * sc + time * 0.08));
    else if (m == 11) { vec3 f = 0.5 + 0.5 * cos(6.2831 * ((1.0 - nv) * 2.2 * sc + fbm(p * 0.5 + time * 0.1) + vec3(0.0, 0.33, 0.67))); see = 0.25 + 0.65 * pow(1.0 - nv, 1.5); col = f * mix(vec3(1.0), A, 0.3); add = f * 0.35 * pow(1.0 - nv, 2.0); rough = 0.05; }
    else if (m == 12) { float v = fbm(p * 1.1 + vec3(0.0, -time * 0.25, time * 0.1)), k = smoothstep(0.42, 0.6, v); col = vec3(0.02, 0.015, 0.015) * (0.5 + fbm(p * 6.0)); add = (mix(vec3(0.0), A * 3.0, k) + vec3(1.0, 0.75, 0.2) * smoothstep(0.55, 0.75, v) * 1.6); rough = 0.9; }
    else if (m == 13) {
        float l = dot(N, sunDir), k = l > 0.55 ? 1.0 : l > 0.05 ? 0.7 : 0.42; vec3 o = a.rgb * k;
        if (dot(N, normalize(sunDir + V)) > mix(0.995, 0.93, rough)) o = b.rgb;
        if (nv < 0.26) o = vec3(0.02);
        oColor = vec4(o * (1.0 + c.x), 1.0); oDist = vec4(length(camPos - vW)); return;
    }
    else if (m == 14) { col = A * (0.4 + 0.6 * nv); add = A * (0.35 * pow(1.0 - nv, 1.5) + 0.25 * max(dot(-N, sunDir), 0.0)); see = 0.72 + 0.28 * pow(1.0 - nv, 2.0); rough = 0.12; }
    else if (m == 15) { float f = pow(1.0 - nv, 2.2); oColor = vec4(a.rgb * f * (1.2 + c.x), f * 0.35); oDist = vec4(length(camPos - vW)); return; }
    else if (m == 16) { float v = smoothstep(0.4, 0.62, fbm(p * 1.6)); col = mix(A, vec3(0.26, 0.09, 0.025) * (0.5 + n3(p * 12.0)), v); metal = 1.0 - v; rough = mix(rough, 0.95, v); }
    else if (m == 17) { float g = n3(p * 16.0), h = n3(p * 23.0 + 9.0); col = mix(A * 0.6, B, smoothstep(0.55, 0.62, g)); col = mix(col, vec3(0.02), smoothstep(0.66, 0.72, h)); rough = min(rough, 0.35); }
    else if (m == 18) { float u = fbm(p * 0.9), w = fbm(p * 0.9 + 11.0); col = u > 0.52 ? A : w > 0.5 ? B : A * 0.3; rough = 0.9; }
    else if (m == 19) {
        vec2 k = q * 9.0, i = floor(k), f = fract(k) - 0.5; float h = h31(vec3(i, 3.0)), d = h < 0.5 ? abs(f.x + f.y) * 0.7 : h < 0.75 ? abs(f.x) : abs(f.y), w = fwidth(k.x) + 0.01;
        float t = 1.0 - smoothstep(0.08, 0.08 + w, d), o = 1.0 - smoothstep(0.2, 0.2 + w, length(f)); o *= step(0.82, h31(vec3(i, 5.0)));
        col = mix(A * 0.35, B, max(t * 0.8, o)); metal = max(t, o); rough = 0.35; add = B * t * step(0.985, fract(h * 7.0 + time * 0.4 + k.x * 0.02)) * 2.0;
    }
    else if (m == 20) {
        vec3 w = vec3(n3(p * 1.5 + time * 0.7), n3(p * 1.5 + 5.0 - time * 0.6), n3(p * 1.5 + 9.0 + time * 0.5)) - 0.5; N = normalize(N + w * 0.55); R = reflect(-V, N); nv = clamp(dot(N, V), 0.0, 1.0);
        col = A * 0.5; rough = 0.04; see = 0.8; add = A * 0.18;
    }
    else if (m == 21) { float l = 0.6 + 0.4 * sin(gl_FragCoord.y * 1.6), g = 0.92 + 0.08 * sin(time * 31.0); vec3 o = a.rgb * (0.3 + 1.1 * pow(1.0 - nv, 1.6)) * l * g; oColor = vec4(o * (1.0 + c.x), 0.25); oDist = vec4(length(camPos - vW)); return; }
    else if (m == 22) { metal = 1.0; N = normalize(N + (n3(p * vec3(2, 90, 2)) - 0.5) * 0.16 * vec3(0, 1, 0)); R = reflect(-V, N); rough = max(rough, 0.28); }
    else if (m == 23) { float v = sin(p.x * 1.7 + time) + sin(p.y * 2.1 - time * 1.3) + sin((p.x + p.z) * 1.3 + time * 0.7) + sin(length(p) * 2.6 - time * 2.0); add = mix(A, B, 0.5 + 0.5 * sin(v * 2.0)) * 0.8; col = vec3(0.02); }
    vec3 H = normalize(sunDir + V), f0 = mix(vec3(0.04), col, metal);
    float r2 = rough * rough, al = r2 * r2, nl = max(dot(N, sunDir), 0.0), nh = max(dot(N, H), 0.0), vh = max(dot(V, H), 0.0), k = nh * nh * (al - 1.0) + 1.0;
    vec3 F = f0 + (1.0 - f0) * pow(1.0 - vh, 5.0), G = f0 + (max(vec3(1.0 - rough), f0) - f0) * pow(1.0 - nv, 5.0);
    vec3 dif = col * (1.0 - metal) * (mix(vec3(0.14, 0.13, 0.13), vec3(0.42, 0.48, 0.56), N.y * 0.5 + 0.5) + vec3(1.0, 0.95, 0.86) * nl * 0.95);
    vec3 spec = F * min(al / (3.14159 * k * k), 60.0) * nl * 0.32 / max(mix(2.0 * nl * nv, nl + nv, r2) * 0.5, 0.05) * 0.5 + world(vW, R, rough) * G;
    vec3 o = dif * see + spec + add + lin(a.rgb) * c.x;
    if (e.x > 5.5) o = mix(vec3(0.72, 0.84, 0.95), o, exp(-max(length(camPos - vW) - 6.0, 0.0) * 0.02));
    oColor = vec4(pow(clamp(o, 0.0, 1.0), vec3(1.0 / 2.2)) * mix(1.0, 1.0, see), see);
    oDist = vec4(length(camPos - vW));
}
