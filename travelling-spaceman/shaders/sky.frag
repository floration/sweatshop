#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
layout(location = 1) out vec4 oc;
vec3 stars(vec3 d, float n, float keep) {
    vec3 a = abs(d); vec2 q; float f; if (a.x > a.y && a.x > a.z) { q = d.yz / a.x; f = d.x > 0.0 ? 1.0 : 2.0; } else if (a.y > a.z) { q = d.xz / a.y; f = d.y > 0.0 ? 3.0 : 4.0; } else { q = d.xy / a.z; f = d.z > 0.0 ? 5.0 : 6.0; }
    q *= n; vec3 h = h33(vec3(floor(q), f * 17.0 + n)); if (h.x > keep) return vec3(0.0); vec2 c = fract(q) - 0.5 - (h.yz - 0.5) * 0.7; float s = h.x / keep, r = length(c); float px = fwidth(q.x) + 1e-5;
    float v = exp(-pow(r / max(0.035 + 0.05 * s * s, px * 0.8), 2.0)) * (0.35 + 1.6 * s * s * s); v += s > 0.85 ? 0.5 * exp(-abs(c.x) * 60.0) * exp(-abs(c.y) * 9.0) + 0.5 * exp(-abs(c.y) * 60.0) * exp(-abs(c.x) * 9.0) : 0.0; // the big ones are four-pointed, as in an old advertisement
    return mix(vec3(1.0, 0.78, 0.55), vec3(0.70, 0.86, 1.0), h.y) * v;
}
// a planet: where it is, how big, its colors, and maybe a ring
bool planet(vec3 d, vec3 c, float r, vec3 a, vec3 b, float ring, inout vec3 col) {
    float k = dot(d, c); if (k < 0.0) return false; vec3 q = d - c * k; float l = length(q) / r; vec3 L = normalize(vec3(-0.6, 0.45, 0.5)); vec3 ax = normalize(vec3(0.35, 1.0, 0.25)); float px = fwidth(l);
    vec3 rp = vec3(0.0); float ra = 0.0; bool front = false; if (ring > 0.0) { float den = dot(d, ax); if (abs(den) > 1e-4) { float t = dot(c, ax) / den; rp = d * t - c; float rr = length(rp) / r; ra = smoothstep(1.35, 1.40, rr) * (1.0 - smoothstep(2.15, 2.2, rr)) * (0.55 + 0.45 * sin(rr * 34.0)) * (1.0 - smoothstep(0.02, 0.0, abs(rr - 1.78))); front = t < 1.0; } }
    if (l < 1.0 + px) { vec3 n = q / r - c * sqrt(max(1.0 - l * l, 0.0)); float lat = dot(n, ax); float bnd = sin(lat * 13.0 + 1.6 * vn(n * 3.0)) * 0.5 + 0.5; float lit = smoothstep(-0.15, 0.75, dot(n, L)); vec3 s = mix(a, b, bnd * 0.8 + 0.2 * vn(n * 14.0)) * (0.05 + 1.05 * lit); s += b * 0.45 * pow(1.0 - max(dot(n, -c), 0.0), 3.0) * lit; col = mix(col, s, 1.0 - smoothstep(1.0 - px, 1.0 + px, l)); }
    if (ra > 0.0 && (front || l > 1.0)) col = mix(col, mix(b, vec3(1.0, 0.92, 0.78), 0.5) * 0.85, ra * 0.8); return true;
}
void main() {
    vec2 q = uv * 2.0 - 1.0; vec3 d = normalize(g.rx.xyz * q.x - g.ry.xyz * q.y - g.rz.xyz); vec3 c = skySoft(d);
    float a = fbm(d * 2.1 + 3.0), b = fbm(d * 3.3 + a * 1.7 + 11.0), v = fbm(d * 7.0 - 5.0); float band = exp(-pow(dot(d, normalize(vec3(0.3, 0.8, -0.5))) * 2.2 + (a - 0.5) * 1.4, 2.0));
    c += g.sc.rgb * pow(smoothstep(0.38, 0.85, b), 1.5) * (0.35 + 1.1 * band) * (0.6 + 0.8 * v); c += g.sb.rgb * band * 0.9 * smoothstep(0.3, 0.75, a); c *= 1.0 - 0.45 * band * smoothstep(0.52, 0.70, v);
    c += stars(d, 26.0, 0.10) * 0.9 + stars(d.zxy, 64.0, 0.10) * 0.55 * (0.5 + band) + stars(d.yzx, 9.0, 0.05) * 1.4;
    planet(d, normalize(vec3(0.62, -0.05, -0.80)), 0.21, vec3(0.86, 0.42, 0.20), vec3(1.0, 0.80, 0.52), 1.0, c); planet(d, normalize(vec3(-0.75, 0.42, 0.28)), 0.09, vec3(0.16, 0.42, 0.46), vec3(0.62, 0.86, 0.76), 0.0, c); planet(d, normalize(vec3(-0.1, -0.7, 0.62)), 0.14, vec3(0.40, 0.18, 0.40), vec3(0.92, 0.55, 0.62), 0.0, c); planet(d, normalize(vec3(0.2, 0.85, 0.5)), 0.05, vec3(0.62, 0.58, 0.50), vec3(0.95, 0.92, 0.82), 0.0, c);
    o = vec4(c, 1.0); oc = vec4(0.45, 0.0, 0.0, 1.0); // softer, but still stars
}
