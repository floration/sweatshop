#version 450
#include "common.glsl"
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec3 vUv;
layout(location = 2) in float vFog;
layout(location = 3) flat in int vMat;
layout(location = 4) in vec3 vWorld;
layout(location = 5) in float vSun;
layout(location = 0) out vec4 o;

struct Caster { vec4 a, b, c, d; };   // see render.h
layout(set = 0, binding = 1, std430) readonly buffer Cast { uvec4 n; Caster s[]; } C;

float h21(vec2 t) {
    uvec2 q = uvec2(ivec2(t) + 32768);
    uint h = q.x * 73856093u ^ q.y * 19349663u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return float(h & 0xffffu) / 65535.0;
}

bool shaded(vec3 p) {
    vec3 L = U.sun.xyz;
    vec3 t1 = normalize(cross(L, vec3(0.0, 1.0, 0.0))), t2 = cross(L, t1); vec2 at = vec2(dot(p, t1), dot(p, t2));      // where a leaf's shadow comes from
    float gaps = 0.6 * h21(floor(at * 1.3)) + 0.4 * h21(floor(at * 4.0) + 77.0);
    for (uint i = 0u; i < C.n.x; i++) {
        Caster k = C.s[i];
        vec3 q = k.a.xyz - p;
        if (k.b.w < 0.5) {            // sphere
            float t = dot(q, L); vec3 e = q - L * t;
            if (t > k.a.w * 0.6 && dot(e, e) < k.a.w * k.a.w) return true;
        } else if (k.b.w < 1.5) {     // box
            vec3 ro = -vec3(dot(q, k.b.xyz), dot(q, k.c.xyz), dot(q, k.d.xyz)), rd = vec3(dot(L, k.b.xyz), dot(L, k.c.xyz), dot(L, k.d.xyz));
            rd = mix(rd, vec3(1e-5), lessThan(abs(rd), vec3(1e-5)));
            vec3 t0 = (-1.0 - ro) / rd, t1 = (1.0 - ro) / rd, lo = min(t0, t1), hi = max(t0, t1);
            float a = max(lo.x, max(lo.y, lo.z)), b = min(hi.x, min(hi.y, hi.z));
            if (b > a && b > 0.05 && a > 0.002) return true;
        } else if (k.b.w > 2.5) {     // the crown of a tree: full of gaps, more of them near the edge
            float t = dot(q, L); vec3 e = q - L * t; float d = dot(e, e) / (k.a.w * k.a.w);
            if (t > k.a.w * 0.6 && d < 1.0 && gaps > 0.37 + 0.40 * d * d) return true;
        } else {                      // capsule: how close the light's ray gets to its middle line
            vec3 u = k.c.xyz - k.a.xyz, w = q; float uu = dot(u, u), uL = dot(u, L), uw = dot(u, w), Lw = dot(L, w), D = uu - uL * uL;
            float s = clamp(D > 1e-6 ? (uL * Lw - uw) / D : 0.0, 0.0, 1.0); vec3 c = w + u * s; float t = dot(c, L); vec3 e = c - L * t;
            if (t > k.a.w * 1.05 && dot(e, e) < k.a.w * k.a.w) return true;
        }
    }
    return false;
}

// a painted line of half width w whose middle is d away. Never thinner than a pixel, only fainter
float line(float d, float w) { float f = max(fwidth(d), 1e-4), e = max(w, f * 0.6); return (1.0 - smoothstep(e - f * 0.5, e + f * 0.5, abs(d))) * min(1.0, w / (f * 0.6)); }
float rectLine(vec2 p, vec2 h) { vec2 q = abs(p) - h; return line(max(q.x, q.y), 0.06); }

vec3 pitch(vec3 c, vec2 p) {
    float far = clamp(1.0 - length(fwidth(p)) * 1.5, 0.0, 1.0);
    c *= (mod(floor((p.y + 60.0) / 6.0), 2.0) < 1.0) ? 1.0 : 0.88;
    c *= 1.0 + (h21(floor(p * 9.0)) - 0.5) * 0.16 * far;
    const vec2 H = vec2(30.0, 45.0);
    float l = rectLine(p, H);
    l = max(l, abs(p.x) < H.x ? line(p.y, 0.06) : 0.0);
    l = max(l, line(length(p) - 8.0, 0.06));
    vec2 q = vec2(p.x, H.y - abs(p.y));          // from the goal line inward
    l = max(l, q.y > 0.0 ? rectLine(q, vec2(16.0, 13.0)) : 0.0);
    l = max(l, q.y > 0.0 ? rectLine(q, vec2(8.0, 5.0)) : 0.0);
    l = max(l, q.y > 13.0 ? line(length(q - vec2(0.0, 9.0)) - 8.0, 0.06) : 0.0);
    l = max(l, 1.0 - smoothstep(0.12, 0.16, length(q - vec2(0.0, 9.0))));
    l = max(l, 1.0 - smoothstep(0.14, 0.18, length(p)));
    return mix(c, vec3(0.93, 0.95, 0.90) * dot(c, vec3(1.0)) / 0.72, l * 0.9);
}

// the small pitch in the park: white lines on turf, or yellow ones on the red court next to it
vec3 park(vec3 c, vec3 uv) {
    vec2 p = uv.xy; bool court = uv.z > 0.5; if (court) p.y += 29.3;
    float far = clamp(1.0 - length(fwidth(uv.xy)) * 1.5, 0.0, 1.0);
    c *= 1.0 + (h21(floor(uv.xy * 11.0)) - 0.5) * (court ? 0.10 : 0.17) * far + (h21(floor(uv.xy * 1.5) + 40.0) - 0.5) * 0.05;
    const vec2 H = vec2(8.0, 13.0);
    float l = rectLine(p, H);
    l = max(l, abs(p.x) < H.x ? line(p.y, 0.05) : 0.0);
    float g = H.y - abs(p.y);
    l = max(l, g > 0.0 ? line(length(vec2(p.x, g)) - 5.0, 0.05) : 0.0);
    l = max(l, 1.0 - smoothstep(0.10, 0.14, length(p)));
    return mix(c, (court ? vec3(0.93, 0.74, 0.30) : vec3(0.93, 0.95, 0.90)) * dot(vCol, vec3(1.0)) / (court ? 1.05 : 0.80), l * 0.9);
}

void main() {
    vec3 c = vCol; int m = vMat & 127; vec2 uv = vUv.xy;
    float far = clamp(1.0 - length(fwidth(uv)) * 0.7, 0.0, 1.0);
    if (m == 5) {                      // the goal's net: squares of string
        vec2 f = abs(fract(uv) - 0.5), w = max(vec2(0.07), fwidth(uv) * 0.7);
        if (max(f.x, f.y) < 0.5 - w.x && max(f.x, f.y) < 0.5 - w.y) discard;
        if (max(w.x, w.y) > 0.28 && mod(floor(gl_FragCoord.x) + floor(gl_FragCoord.y), 2.0) < 1.0) discard;      // too far off for strings
    }
    if (m == 8) {                      // the fence: thin wires, further off only a haze of dots
        vec2 f = abs(fract(uv) - 0.5), fw = fwidth(uv), w = max(vec2(0.03, 0.05), fw * 0.5);
        if (max(fw.x, fw.y) > 0.34) { ivec2 q = ivec2(gl_FragCoord.xy); if (((q.x + (q.y >> 1)) & 1) != 0 || (q.y & 1) != 0) discard; }
        else if (f.x < 0.5 - w.x && f.y < 0.5 - w.y) discard;
    }
    if (m == 9) {                      // leaves: a clump of light and dark squares with holes
        float d = distance(vWorld, U.cam.xyz), s = d < 14.0 ? 5.0 : d < 30.0 ? 2.5 : 1.25; vec3 q = floor(vWorld * s + 0.01); float h = h21(q.xy + q.z * vec2(17.0, 31.0));
        if (h < 0.16) discard; c *= 0.72 + 0.5 * h;
    }
    if (m == 10) c = park(c, vUv);
    if (m == 1) c = pitch(c, uv);
    else if (m == 2) c *= mod(floor(uv.x) + floor(uv.y), 2.0) < 1.0 ? 1.0 : mix(0.92, 0.82, far);
    else if (m == 3) c *= 1.0 + (h21(floor(uv * 6.0)) - 0.5) * 0.22 * far;
    else if (m == 4) { float s = fract(uv.x); c *= (s < 0.05 ? mix(1.0, 0.7, far) : 1.0) * (0.94 + 0.12 * h21(vec2(floor(uv.x), 3.0))); }
    else if (m == 7) { vec2 b = vec2(uv.x + mod(floor(uv.y), 2.0) * 0.5, uv.y); vec2 f = fract(b); if (f.x < 0.06 || f.y < 0.1) c *= mix(1.0, 0.75, far); c *= 0.95 + 0.1 * h21(floor(b)) * far; }
    else if (m == 6) {                 // the ball: twelve black patches where a classic one has them, seams between the white ones
        vec3 d = normalize(vUv); const float G = 1.6180340; vec3 a = abs(d);
        float p = max(dot(a, vec3(0.0, 1.0, G)), max(dot(a, vec3(1.0, G, 0.0)), dot(a, vec3(G, 0.0, 1.0)))) / 1.9021130;
        float e = fwidth(p) * 0.5;
        c = mix(c, c * vec3(0.10, 0.10, 0.12), smoothstep(0.928 - e, 0.928 + e, p));
        if (dot(d, normalize(vec3(1.0, 1.0, 1.0))) > 0.955) c *= vec3(1.0, 0.36, 0.22);      // one red patch, so its spin is easy to follow
    }
    if (vMat < 128 && vSun > 0.01 && shaded(vWorld)) c *= 1.0 - vSun * 0.92;
    c = mix(c, U.fogCol.rgb, vFog);
    o = vec4(crush(c, gl_FragCoord.xy), 1.0);
}
