#version 450
#extension GL_GOOGLE_include_directive : enable
#define OWN_GUY      // his own shapes do not shade him the ordinary way, see selfVis
#include "common.glsl"
#include "light.glsl"
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec2 vUv;
layout(location = 2) in vec3 vNrm;
layout(location = 3) flat in int vPart;
layout(location = 4) in vec3 vWorld;
layout(location = 5) in vec3 vOwn;
layout(location = 6) in float vOpen;
layout(location = 7) flat in int vBone;
layout(location = 0) out vec4 o;

float n3(vec3 p) { return (vnoise(p.xy + p.z * 0.71) + vnoise(p.zy + p.x * 0.63 + 17.0) + vnoise(p.xz + p.y * 0.57 + 31.0)) / 3.0; }
// arm on chest, book on lap: his shapes a little thinner than they are, so that no part of him shades itself
float selfVis(vec3 p, vec3 n) {
    float v = 1.0; p += n * 0.012; vec3 L = U.sun.xyz; for (uint i = C.n.z; i < C.n.x; i++) { Caster k = C.s[i]; vec3 q = k.a.xyz - p; if (k.b.w > 0.5) { vec3 u = k.c.xyz - k.a.xyz; float uu = dot(u, u), uL = dot(u, L), D = uu - uL * uL; q += u * clamp(D > 1e-6 ? (uL * dot(L, q) - dot(u, q)) / D : 0.0, 0.0, 1.0); } float t = dot(q, L), r = k.a.w * 0.78, d = length(q - L * t); v *= 1.0 - (1.0 - smoothstep(r - 0.010, r + 0.010, d)) * smoothstep(r * 0.4, r * 1.1, t); } return v;
}

void main() {
    vec3 p = vOwn, n = normalize(vNrm), P = vWorld; float px = max(length(fwidth(p)) * 0.6, 1e-5); Surf s; s.alb = lin(vCol); s.rough = 0.6; s.spec = 1.0; s.ao = vOpen; s.wrap = 0.0; vec4 X = U.bone[vBone * 3], Y = U.bone[vBone * 3 + 1], Z = U.bone[vBone * 3 + 2];
    #define FINE(f) clamp(1.4 - px * (f), 0.0, 1.0)
    vec3 an = abs(n); vec2 weave = an.y > max(an.x, an.z) ? p.xz : an.x > an.z ? p.zy : p.xy;      // cloth is woven along itself, not cut out of a block
    if (vPart == 0) {               // skin
        float a = n3(p * 420.0) - 0.5, b = n3(p * 90.0) - 0.5; s.alb *= 1.0 + a * 0.10 * FINE(420.0) + b * 0.14; s.alb.r *= 1.0 + 0.05 * b; s.rough = 0.48 + 0.10 * b; s.spec = 0.55; s.wrap = 0.28;
    } else if (vPart == 1) {        // jersey: fine columns, a little fluff
        float w = sin(weave.x * 1500.0) * sin(weave.y * 1500.0); s.alb *= 1.0 + w * 0.12 * FINE(1000.0) + (n3(p * 160.0) - 0.5) * 0.22 * FINE(160.0) + (n3(p * 22.0) - 0.5) * 0.12; if (vBone >= 11 && p.y < -0.205) { float a = atan(p.x, p.z); s.alb *= 0.86 + 0.22 * smoothstep(-0.5, 0.5, sin(a * 38.0)) * FINE(150.0); } s.rough = 0.92; s.spec = 0.25; s.wrap = 0.18;
    } else if (vPart == 2) {        // twill
        float w = sin((weave.x + weave.y) * 1500.0); s.alb *= 1.0 + w * 0.03 * FINE(1000.0) + (n3(p * vec3(300.0, 40.0, 40.0)) - 0.5) * 0.10 * FINE(300.0) + (n3(p * 60.0) - 0.5) * 0.16; s.rough = 0.85; s.spec = 0.3; s.wrap = 0.10;
    } else if (vPart == 3) {        // a knitted hat, ribbed
        float a = atan(p.x, p.z + 0.009), k = FINE(260.0), r = sin(a * 40.0), y = p.y * 620.0 + abs(r) * 1.6; vec3 t = normalize(vec3(cos(a), 0.0, -sin(a))); n = normalize(n + t * cos(a * 40.0) * 0.55 * k); s.alb *= mix(0.84, (0.60 + 0.34 * smoothstep(-0.9, 0.5, r)) * (0.90 + 0.16 * sin(y)), k); s.rough = 0.95; s.spec = 0.2; s.wrap = 0.22;
    } else if (vPart == 4) {        // hair
        float a = atan(p.x, p.z), h = vnoise(vec2(a * 70.0, p.y * 130.0)) * 0.6 + vnoise(vec2(a * 160.0, p.y * 190.0 + 5.0)) * 0.4; s.alb *= 0.62 + 0.85 * mix(0.45, h, FINE(260.0)); s.rough = 0.55; s.spec = 0.35; s.wrap = 0.2;
    } else if (vPart == 5) { s.rough = 0.22;
    } else if (vPart == 6) {        // a page of print
        vec2 q = vUv; vec2 e = min(q, 1.0 - q); float row = q.y * 27.0, l = step(0.10, e.y) * step(0.10, e.x), bl = step(0.13, fract(sin(floor(row) * 7.13) * 41.7) + step(q.x, 0.62)), w = step(0.20, vnoise(vec2(q.x * 46.0, floor(row) * 3.7))), k = FINE(420.0), ink = smoothstep(0.24, 0.32, fract(row)) * smoothstep(0.72, 0.64, fract(row)); s.alb *= 1.0 - 0.72 * l * bl * mix(0.22, ink * w, k); s.alb *= 0.80 + 0.20 * smoothstep(0.0, 0.10, abs(p.x) / 0.11); s.rough = 0.9; s.spec = 0.3; s.wrap = 0.3;
    } else if (vPart == 7) { s.rough = 0.42; s.alb *= 0.94 + 0.12 * n3(p * 240.0);
    } else if (vPart == 8) { s.rough = 0.20; s.spec = 1.6;
    } else if (vPart == 9) {        // an eye
        vec3 d = normalize(p); float r = acos(clamp(d.z, -1.0, 1.0)), a = atan(d.y, d.x), w = px / 0.0135; vec3 iris = lin(vec3(0.24, 0.42, 0.48)) * (0.7 + 0.7 * vnoise(vec2(a * 9.0, r * 14.0))) * (0.55 + 0.9 * smoothstep(0.16, 0.38, r)); s.alb = mix(s.alb, lin(vec3(0.10, 0.12, 0.14)), 1.0 - smoothstep(0.44 - w, 0.44 + w, r)); s.alb = mix(s.alb, iris, 1.0 - smoothstep(0.405 - w, 0.405 + w, r)); s.alb = mix(s.alb, vec3(0.004), 1.0 - smoothstep(0.17 - w, 0.17 + w, r)); s.alb = mix(s.alb, s.alb * vec3(1.0, 0.72, 0.68), smoothstep(0.75, 1.3, r)); s.rough = 0.08; s.wrap = 0.2; s.ao = 0.72;
    } else { s.rough = 0.8; s.spec = 0.4; }
    s.n = normalize(vec3(dot(X.xyz, n), dot(Y.xyz, n), dot(Z.xyz, n))); if (vPart >= 6 && vPart <= 7 && dot(s.n, U.cam.xyz - P) < 0.0) s.n = -s.n;      // paper has two sides
    s.ao *= bodyAO(P, s.n, -1); vec3 c = light(s, P, mapVis(P, s.n, true) * bodyVis(P, -1) * selfVis(P, s.n));
    if (vPart == 0) c += s.alb * vec3(0.30, 0.07, 0.03) * U.sunCol.rgb * pow(clamp(1.0 - abs(dot(s.n, U.sun.xyz)), 0.0, 1.0), 4.0) * 0.35;      // light that has been through the skin, where day turns to shade
    o = vec4(screen(finish(c, P)), 1.0);
}
