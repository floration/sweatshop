#version 450
// Something for effects to be laid over: a table with things on it, a street at night, a valley, or an empty studio.
layout(set = 0, binding = 0) uniform Frame {
    vec2 res; float time; float frame;
    vec3 camPos; float aspect;
    vec3 camRight; float pxSize;
    vec3 camUp; float tanHalf;
    vec3 camFwd; float zA;
    vec3 sunDir; float zB;
};
layout(set = 0, binding = 1) uniform Which { vec4 kind; vec4 blob[32]; }; // 1 table, 2 street, 3 valley, 4 studio, 5 a photo (y: its width over its height), 6 a checker floor. z: only the floor, no sky. w: how many props there are, each with a soft shadow (place, size)
layout(set = 0, binding = 2) uniform sampler2D photo;
layout(location = 0) out vec4 oColor;
layout(location = 1) out vec4 oDist;

float h21(vec2 p) {
    uvec2 q = uvec2(ivec2(floor(p)));
    uint x = (q.x * 1597334677u) ^ (q.y * 3812015801u);
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15;
    return float(x >> 8) / 16777216.0;
}
float n2(vec2 p) {
    vec2 i = floor(p), f = p - i, u = f * f * (3.0 - 2.0 * f);
    return mix(mix(h21(i), h21(i + vec2(1, 0)), u.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), u.x), u.y);
}
float fbm2(vec2 p, int n) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < n; i++) { s += a * n2(p); p = mat2(0.8, 0.6, -0.6, 0.8) * p * 2.03 + 7.1; a *= 0.5; }
    return s;
}
float box(vec3 p, vec3 b, float r) { vec3 q = abs(p) - b + r; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0) - r; }
vec2 u2(vec2 a, vec2 b) { return a.x < b.x ? a : b; }

vec2 table(vec3 p) {
    vec2 d = vec2(p.y, 1.0);
    d = u2(d, vec2(length(p - vec3(-0.75, 0.5, 0.1)) - 0.5, 2.0));
    vec3 q = p - vec3(0.55, 0.36, -0.35);
    q.xz = mat2(0.86, -0.5, 0.5, 0.86) * q.xz;
    d = u2(d, vec2(box(q, vec3(0.36), 0.04), 3.0));
    q = p - vec3(0.35, 0.14, 0.75);
    d = u2(d, vec2(length(vec2(length(q.xz) - 0.3, q.y)) - 0.14, 4.0));
    q = p - vec3(-0.2, 0.6, -0.9);
    d = u2(d, vec2(max(length(q.xz) - 0.2 - 0.06 * cos(q.y * 5.0), abs(q.y) - 0.6) * 0.8, 5.0));
    return d;
}
float hill(vec2 p) {
    float r = length(p), k = fbm2(p * 0.028, 6);
    return (k - 0.42) * 46.0 * smoothstep(4.0, 75.0, r) - 1.2;
}
vec3 skyDay(vec3 d) {
    vec3 c = mix(vec3(0.78, 0.84, 0.88), vec3(0.28, 0.48, 0.76), pow(clamp(d.y, 0.0, 1.0), 0.55));
    float s = max(dot(d, sunDir), 0.0);
    c += vec3(1.0, 0.85, 0.6) * (0.22 * pow(s, 8.0) + 1.4 * smoothstep(0.9993, 0.9997, s));
    if (d.y > 0.02) {
        vec2 q = d.xz / d.y;
        c = mix(c, vec3(0.97), smoothstep(0.5, 0.78, fbm2(q * 1.1 + time * 0.01, 5)) * smoothstep(0.02, 0.25, d.y) * 0.85);
    }
    return c;
}
void main() {
    vec2 q = vec2((gl_FragCoord.x - 0.5 * res.x) / res.y, 0.5 - gl_FragCoord.y / res.y);
    vec3 o = camPos, d = normalize(camFwd + (camRight * q.x + camUp * q.y) * 2.0 * tanHalf), c = vec3(0.0);
    float t = 10000.0;
    if (kind.x > 5.5) {
        vec3 hz = vec3(0.72, 0.84, 0.95);
        c = mix(hz, vec3(0.09, 0.2, 0.55), pow(clamp(d.y, 0.0, 1.0), 0.6));
        if (d.y < -0.0005 && o.y > -1.0) {
            t = (o.y + 1.0) / -d.y;
            vec2 p = o.xz + d.xz * t, w = max(abs(dFdx(p)) + abs(dFdy(p)), vec2(1e-4)), i = 2.0 * (abs(fract((p - 0.5 * w) * 0.5) - 0.5) - abs(fract((p + 0.5 * w) * 0.5) - 0.5)) / w; // the checker averaged over the pixel
            float sh = 1.0;
            for (int k = 0; k < int(kind.w); k++) {
                vec3 b = blob[k].xyz;
                float r = blob[k].w, up = max(b.y + 1.0, 0.0);
                vec2 at = b.xz - sunDir.xz / max(sunDir.y, 0.35) * up * 0.7;
                float s = length(p - at) / (r * (1.0 + up * 0.2));
                sh *= 1.0 - 0.75 * exp(-s * s * 2.2) / (1.0 + up * 0.35);
            }
            c = mix(vec3(0.03), vec3(0.88), 0.5 - 0.5 * i.x * i.y) * sh;
            c = pow(mix(hz * hz, c, exp(-t * 0.04)), vec3(0.75));
        } else if (kind.z > 0.5) discard;
        if (d.y >= -0.0005) c += vec3(1.0, 0.95, 0.85) * pow(max(dot(d, sunDir), 0.0), 400.0);
    } else if (kind.x > 4.5) {
        vec2 uv = q;
        uv.x /= max(aspect, kind.y);
        uv.y *= kind.y / max(aspect, kind.y);
        if (kind.y < aspect) uv.y = q.y * kind.y / aspect;
        else uv = vec2(q.x / kind.y, q.y);
        c = textureLod(photo, vec2(uv.x + 0.5, 0.5 - uv.y), 0.0).rgb;
        t = 10.0;
    } else if (kind.x > 3.5) {
        c = mix(vec3(0.115, 0.125, 0.135), vec3(0.235, 0.25, 0.265), smoothstep(-0.7, 0.5, d.y));
    } else if (kind.x > 2.5) {
        c = skyDay(d);
        o.y = max(o.y, hill(o.xz) + 0.6);
        float s = 0.05, last = 0.0;
        bool hit = false;
        for (int i = 0; i < 150; i++) {
            vec3 p = o + d * s;
            float h = p.y - hill(p.xz);
            if (h < 0.002 * s) { hit = true; break; }
            last = s;
            s += max(h * 0.42, 0.01 * s);
            if (s > 420.0) break;
        }
        if (hit) {
            for (int i = 0; i < 7; i++) { float m = (s + last) * 0.5; vec3 p = o + d * m; if (p.y < hill(p.xz)) s = m; else last = m; }
            vec3 p = o + d * s;
            float e = max(0.03, 0.002 * s);
            vec3 n = normalize(vec3(hill(p.xz - vec2(e, 0)) - hill(p.xz + vec2(e, 0)), 2.0 * e, hill(p.xz - vec2(0, e)) - hill(p.xz + vec2(0, e))));
            float v = fbm2(p.xz * 0.9, 4), sh = 1.0, k = 0.5;
            for (int i = 0; i < 18; i++) { vec3 w = p + n * 0.2 + sunDir * k; sh = min(sh, clamp(6.0 * (w.y - hill(w.xz)) / k + 0.5, 0.0, 1.0)); k *= 1.35; }
            vec3 g = mix(vec3(0.19, 0.27, 0.09), vec3(0.4, 0.42, 0.17), v);
            g = mix(g, mix(vec3(0.33, 0.3, 0.27), vec3(0.5, 0.47, 0.43), v), smoothstep(0.86, 0.7, n.y));
            g = mix(g, vec3(0.9, 0.93, 0.97), smoothstep(9.0, 13.0, p.y + v * 3.0) * smoothstep(0.6, 0.8, n.y));
            c = g * (vec3(0.42, 0.5, 0.62) * (0.7 + 0.3 * n.y) + vec3(1.15, 1.05, 0.88) * max(dot(n, sunDir), 0.0) * sh);
            c = mix(c, skyDay(normalize(vec3(d.x, 0.02, d.z))), 1.0 - exp(-s * 0.0035));
            t = s;
        }
    } else if (kind.x > 1.5) { // a street: every house is a box in its own cell, walked through one by one
        c = mix(vec3(0.075, 0.06, 0.11), vec3(0.015, 0.02, 0.05), smoothstep(0.0, 0.5, d.y));
        c += step(0.9965, h21(floor(d.xz / max(d.y, 0.05) * 90.0))) * step(0.08, d.y) * 0.6;
        o.y = max(o.y, 0.3);
        vec3 n = vec3(0.0);
        float id = 0.0;
        if (d.y < 0.0) { t = -o.y / d.y; n = vec3(0, 1, 0); id = 1.0; }
        for (int side = 0; side < 2; side++) { // fronts along x = -5 and x = 5
            float sx = side == 0 ? -5.0 : 5.0, s = (sx - o.x) / d.x;
            if (s <= 0.0 || s > t) continue;
            vec3 p = o + d * s;
            float cell = floor(p.z / 6.0), high = 6.0 + floor(h21(vec2(cell, sx)) * 5.0) * 3.0;
            if (p.y < high) { t = s; n = vec3(-sign(sx), 0, 0); id = 2.0; }
        }
        if (id > 0.0 && t < 160.0) {
            vec3 p = o + d * t;
            if (id < 1.5) {
                float wet = smoothstep(0.42, 0.62, fbm2(p.xz * 0.7, 4)), road = smoothstep(3.6, 3.5, abs(p.x));
                c = mix(vec3(0.07, 0.07, 0.075), vec3(0.035, 0.036, 0.042), road) * (0.75 + 0.5 * n2(p.xz * 40.0));
                c = mix(c, vec3(0.42, 0.4, 0.3), road * smoothstep(0.08, 0.05, abs(p.x)) * step(0.5, fract(p.z * 0.25)));
                for (int i = -4; i <= 4; i++) {
                    float lz = (floor(p.z / 8.0) + float(i)) * 8.0 + 4.0;
                    vec3 l = vec3(mod(lz, 16.0) < 8.0 ? -3.9 : 3.9, 4.4, lz), w = l - p;
                    float q2 = dot(w, w);
                    c += (vec3(0.09, 0.075, 0.05) + c) * vec3(1.0, 0.66, 0.32) * 9.0 * w.y / (q2 * sqrt(q2)) * 2.2;
                    vec3 r = reflect(d, normalize(vec3((n2(p.xz * 9.0) - 0.5) * 0.09, 1.0, (n2(p.xz * 9.0 + 5.0) - 0.5) * 0.09)));
                    c += vec3(1.0, 0.7, 0.38) * wet * pow(max(dot(r, normalize(w)), 0.0), 220.0) * 1.1;
                }
            } else {
                vec2 g = vec2(p.z / 1.5, p.y / 3.0), f = fract(g) - 0.5, w = abs(f) - vec2(0.27, 0.3);
                float on = step(0.52, h21(floor(g) + n.x * 31.0)), win = step(max(w.x, w.y), 0.0) * step(1.0, g.y);
                vec3 lamp = mix(vec3(1.0, 0.72, 0.36), vec3(0.6, 0.78, 1.0), step(0.8, h21(floor(g) + 9.0)));
                c = vec3(0.1, 0.075, 0.07) * (0.5 + 0.9 * h21(vec2(floor(p.z / 6.0), n.x))) * (0.7 + 0.3 * n2(vec2(p.z * 3.0, p.y * 14.0)));
                float k = mod(p.z + (n.x > 0.0 ? 4.0 : 12.0), 16.0) - 8.0;
                c += c * vec3(1.0, 0.66, 0.32) * 16.0 / (2.0 + k * k + (p.y - 4.4) * (p.y - 4.4));
                c = mix(c, mix(vec3(0.02, 0.025, 0.035), lamp * (0.55 + 0.45 * n2(g * 5.0)), on), win);
                if (g.y < 1.0 && abs(p.y - 2.5) < 0.22 && h21(vec2(floor(p.z / 6.0), 4.0)) > 0.35) c = mix(vec3(1.0, 0.15, 0.4), vec3(0.1, 0.9, 0.95), step(0.5, h21(vec2(floor(p.z / 6.0), 8.0)))) * step(abs(fract(p.z / 6.0) - 0.5), 0.3);
            }
            c = mix(c, vec3(0.075, 0.06, 0.11), 1.0 - exp(-t * 0.012));
        } else t = 10000.0;
        for (int i = -1; i < 14; i++) { // lamps with their glow
            float lz = (floor(o.z / 8.0) + (d.z > 0.0 ? 1.0 : -1.0) * float(i)) * 8.0 + 4.0;
            vec3 l = vec3(mod(lz, 16.0) < 8.0 ? -3.9 : 3.9, 4.4, lz) - o;
            float k = dot(l, d), r = length(l - d * k);
            if (k > 0.1 && k < t + 0.5) { c += vec3(1.0, 0.7, 0.36) * (1.6 * smoothstep(0.17, 0.12, r) + 0.018 / (r * r + 0.03) * exp(-k * 0.02)); if (r < 0.15) t = k; }
        }
    } else if (kind.x > 0.5) {
        c = mix(vec3(0.30, 0.31, 0.33), vec3(0.62, 0.64, 0.66), smoothstep(-0.1, 0.6, d.y));
        float s = 0.0;
        vec2 h = vec2(0.0);
        bool hit = false;
        o.y = max(o.y, 0.05);
        for (int i = 0; i < 110; i++) {
            h = table(o + d * s);
            if (h.x < 0.0006 * (1.0 + s)) { hit = true; break; }
            s += h.x;
            if (s > 60.0) break;
        }
        if (hit) {
            vec3 p = o + d * s;
            vec2 e = vec2(0.001, 0.0);
            vec3 n = normalize(vec3(table(p + e.xyy).x - table(p - e.xyy).x, table(p + e.yxy).x - table(p - e.yxy).x, table(p + e.yyx).x - table(p - e.yyx).x));
            vec3 m = h.y < 1.5 ? mix(vec3(0.60, 0.57, 0.52), vec3(0.33, 0.36, 0.37), mod(floor(p.x * 1.5) + floor(p.z * 1.5), 2.0)) : h.y < 2.5 ? vec3(0.8, 0.22, 0.13) : h.y < 3.5 ? vec3(0.16, 0.42, 0.55) : h.y < 4.5 ? vec3(0.88, 0.66, 0.2) : vec3(0.85, 0.84, 0.8);
            float sh = 1.0, k = 0.02, ao = clamp(table(p + n * 0.15).x / 0.15, 0.0, 1.0);
            for (int i = 0; i < 40; i++) { float w = table(p + n * 0.004 + sunDir * k).x; sh = min(sh, 10.0 * w / k); k += clamp(w, 0.01, 0.2); if (sh < 0.01 || k > 6.0) break; }
            c = m * (vec3(0.38, 0.42, 0.48) * (0.6 + 0.4 * n.y) * (0.35 + 0.65 * ao) + vec3(1.0, 0.93, 0.82) * max(dot(n, sunDir), 0.0) * clamp(sh, 0.0, 1.0));
            if (h.y > 1.5) c += pow(max(dot(n, normalize(sunDir - d)), 0.0), 70.0) * clamp(sh, 0.0, 1.0) * 0.6;
            c = mix(c, vec3(0.46, 0.475, 0.495), 1.0 - exp(-s * s * 0.0025));
            t = s;
        }
    }
    oColor = vec4(c, 1.0);
    oDist = vec4(t);
    gl_FragDepth = kind.w > 0.5 && kind.x != 4.0 && kind.x != 5.0 && t < 9999.0 ? clamp(zB / max(t * dot(d, camFwd), 0.0001), 0.0, 1.0) : 0.0; // props can stand behind a hill
}
