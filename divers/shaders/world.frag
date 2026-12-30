#version 450
#include "common.glsl"
layout(location = 0) in vec3 vCol;
layout(location = 1) noperspective in vec2 vUv;
layout(location = 2) in float vFog;
layout(location = 3) flat in int vMat;
layout(location = 4) in vec3 vWorld;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 1, std430) readonly buffer Spr { uint pal[256]; uint px[]; } S;   // the sprites, see sprite.frag

float solid(vec2 uv) {   // is there any of him at this place of the picture
    ivec2 t = ivec2(floor(uv * 128.0)); if (any(lessThan(t, ivec2(0))) || any(greaterThan(t, ivec2(127)))) return 0.0;
    uint at = (uint(U.shR.w) * 128u + uint(t.y)) * 128u + uint(t.x); return (S.px[at >> 2] >> ((at & 3u) * 8u) & 255u) != 0u ? 1.0 : 0.0;
}
// how much of the light he and his canopy keep from p. The farther away he is, the softer the edge
float shadow(vec3 p, vec3 n) {
    vec3 L = U.shL.xyz; if (U.shO.w <= 0.0 || dot(n, L) <= 0.0) return 0.0;
    float t = dot(U.shO.xyz - p, L), s = 0.0;
    if (t > 0.35 && t < U.shD.w) {
        vec3 q = p + L * t - U.shO.xyz; vec2 uv = vec2(dot(q, U.shR.xyz), dot(q, U.shD.xyz));
        if (all(greaterThan(uv, vec2(-0.3))) && all(lessThan(uv, vec2(1.3)))) {
            float b = min(t * 0.005 * length(U.shR.xyz), 0.12);
            for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) s += solid(uv + vec2(x, y) * b) / 9.0;
        }
    }
    if (U.shL.w > 0.5) {
        vec3 up = normalize(cross(U.caS.xyz, U.caF.xyz)); float d = dot(L, up), k = abs(d) > 0.05 ? dot(U.caC.xyz - p, up) / d : -1.0;
        if (k > 0.8 && k < U.shD.w + 12.0) { vec3 q = p + L * k - U.caC.xyz; vec2 a = abs(vec2(dot(q, U.caS.xyz), dot(q, U.caF.xyz))), e = k * 0.005 * vec2(length(U.caS.xyz), length(U.caF.xyz)) + 0.02;
            a = 1.0 - smoothstep(1.0 - e, 1.0 + e, a); s = max(s, a.x * a.y); }
    }
    return s * U.shO.w;
}

float h21(vec2 t) {
    uvec2 q = uvec2(ivec2(t) + 32768);
    uint h = q.x * 73856093u ^ q.y * 19349663u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return float(h & 0xffffu) / 65535.0;
}
float vn(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y);
}

void main() {
    vec3 c = vCol, gn = cross(dFdx(vWorld), dFdy(vWorld)); if (dot(gn, U.cam.xyz - vWorld) < 0.0) gn = -gn;
    int m = vMat & 127;
    vec2 uv = vUv;
    vec2 t = floor(uv);                 // texel
    float n = h21(t);
    float tm = U.cam.w;
    if (m == 1) {                       // grass: speckled texels
        c *= 0.86 + 0.24 * n;
    } else if (m == 2 || m == 3) {      // crop rows
        float a = m == 2 ? uv.x : uv.y;
        float row = step(0.5, fract(a * 0.5));
        c *= (0.8 + 0.25 * row) * (0.94 + 0.1 * n);
    } else if (m == 4) {                // sand: ripples and grains
        float rip = step(0.62, fract(uv.x * 0.35 + vn(uv * 0.15) * 2.0));
        c *= (0.92 + 0.1 * n) * (1.0 - 0.1 * rip);
    } else if (m == 5) {                // rock: blotches and strata
        float s = step(0.5, fract(vWorld.y * 0.09 + vn(uv * 0.2) * 0.8));
        c *= (0.78 + 0.22 * vn(t * 0.5)) * (0.88 + 0.14 * s);
    } else if (m == 6) {                // snow
        c *= 0.95 + 0.08 * n;
    } else if (m == 7) {                // water: crawling glints
        float w = sin(uv.x * 0.9 + tm * 1.1 + sin(uv.y * 0.6 + tm * 0.7) * 1.5) * sin(uv.y * 0.7 - tm * 0.9);
        c *= 0.9 + 0.1 * n;
        if (w > 0.55) c = mix(c, U.sunCol.rgb * 0.9 + 0.15, 0.35);
    } else if (m == 8) {                // road / runway: dashes down the middle
        float mid = abs(fract(uv.y) - 0.5);
        float dash = step(0.5, fract(uv.x * 0.08));
        c *= 0.9 + 0.12 * n;
        if (mid < 0.04 && dash > 0.5) c = vec3(0.85, 0.82, 0.6);
    } else if (m == 9) {                // building windows
        vec2 f = fract(uv);
        bool win = f.x > 0.25 && f.x < 0.75 && f.y > 0.3 && f.y < 0.8;
        if (win) {
            float lit = step(0.45, n) * U.skyHor.w;
            c = mix(vec3(0.12, 0.16, 0.24) + vec3(0.25, 0.3, 0.35) * (1.0 - U.skyHor.w), vec3(1.0, 0.82, 0.45), lit);
        }
    } else if (m == 10) {               // roof tiles
        float r = step(0.75, fract(uv.y)) + step(0.85, fract(uv.x + floor(uv.y) * 0.5));
        c *= 1.0 - 0.18 * min(r, 1.0);
    } else if (m == 11) {               // the landing target: rings out from the middle
        float r = length(uv) * 5.0;
        int b = int(r);
        c = (b & 1) == 0 ? vec3(0.95, 0.95, 0.9) : vec3(0.85, 0.12, 0.1);
        if (r < 1.0) c = vec3(1.0, 0.85, 0.1);
        if (r > 5.0) c = vCol;
        c *= max(U.sun.w + 0.75 * U.sunCol.rgb, vec3(0.3));
    } else if (m == 12) {               // stripes along u
        float s = step(0.5, fract(uv.x));
        c *= mix(0.55, 1.0, s);
    } else if (m == 13) {               // leaves
        c *= 0.75 + 0.4 * n;
    } else if (m == 14) {               // cloud deck: screen-door transparency
        float d = vn(uv) * 0.6 + vn(uv * 2.3 + 7.0) * 0.3 + vn(uv * 5.1) * 0.1;
        float cov = U.cloud.y;
        float a = smoothstep(1.0 - cov, 1.0 - cov + 0.18, d);
        if (a < bayer(gl_FragCoord.xy)) discard;
        c *= (0.9 + 0.15 * d) * mix(vec3(1.0), vec3(0.10, 0.13, 0.21), U.cloud.w);
    } else if (m == 19) {               // granite: slabs with joints between them, every one a little different, streaked from top to bottom
        float x = uv.x * 2.0, y = vWorld.y, w = x + 60.0 * vn(vec2(x * 0.012, y * 0.006)) + 11.0 * vn(vec2(x * 0.05, y * 0.028)), k = w / 46.0, col = floor(k), hh = 60.0 + 190.0 * h21(vec2(col, 3.0));
        float ry = (y + 260.0 * h21(vec2(col, 9.0)) + 34.0 * vn(vec2(x * 0.045, y * 0.01))) / hh, row = floor(ry), far = clamp(length(vWorld - U.cam.xyz) / 1400.0, 0.0, 1.0);
        c *= 0.93 + 0.14 * h21(vec2(col, row)); c *= 0.72 + 0.20 * vn(vec2(x * 0.09, y * 0.06)) + 0.16 * vn(vec2(x * 0.30, y * 0.20)) + 0.20 * mix(vn(vec2(x * 1.3, y * 1.1)), 0.5, far);      // blotches the same size both ways, or it looks like wood
        float thin = 1.0 - smoothstep(220.0, 800.0, length(vWorld - U.cam.xyz));      // farther off a joint is thinner than a pixel and would only be specks
        float jx = abs(fract(k) - 0.5) * 2.0, jy = abs(fract(ry) - 0.5) * 2.0;
        c *= 1.0 - 0.36 * thin * smoothstep(0.970 - 0.05 * far, 0.99, jx) * smoothstep(0.40, 0.62, vn(vec2(col * 7.0, y * 0.013))); c *= 1.0 - 0.30 * thin * smoothstep(0.984 - 0.012 * far, 0.994, jy) * smoothstep(0.35, 0.6, vn(vec2(x * 0.06, row * 5.0)));
    } else if (m == 16) {               // falling water: streaks that run down, torn apart where it is thin
        float e = abs(uv.x - 0.5) * 2.0, d = vn(vec2(uv.x * 11.0, uv.y * 0.045 - tm * 1.9)) * 0.6 + vn(vec2(uv.x * 27.0, uv.y * 0.11 - tm * 3.6)) * 0.4;
        float a = vCol.r * (1.0 - e * e) * smoothstep(0.62 - 0.62 * vCol.r, 1.05 - 0.45 * vCol.r, d);
        if (a < bayer(gl_FragCoord.xy)) discard;
        c = vec3(0.84, 0.90, 0.95) * (0.80 + 0.30 * d) * min(U.sun.w + 0.62 * U.sunCol.rgb, vec3(1.1));
    } else if (m == 15) {               // checker
        c *= (mod(t.x + t.y, 2.0) < 1.0) ? 1.0 : 0.7;
    }
    if (vMat < 128 && m != 14) c *= 1.0 - shadow(vWorld, gn);
    c = mix(c, U.fogCol.rgb, vFog);
    o = vec4(psx(c, gl_FragCoord.xy), 1.0);
}
