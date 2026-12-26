#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "light.glsl"
#include "turf.glsl"
#include "leaf.glsl"
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec3 vUv;
layout(location = 2) in vec3 vNrm;
layout(location = 3) flat in int vMat;
layout(location = 4) in vec3 vWorld;
layout(location = 0) out vec4 o;      // alpha: how much of the pixel is covered (nets, wire, leaves)

float keep(vec2 fw, float freq) { return clamp(1.5 - max(fw.x, fw.y) * freq * 1.6, 0.0, 1.0); }      // a pattern fades out before it gets finer than the pixels
vec2 strings(vec2 f, vec2 w, vec2 fw) { return clamp((w - f) / max(fw, vec2(1e-4)) + 0.5, 0.0, 1.0) * max(min(vec2(1.0), 2.0 * w / max(fw, vec2(1e-4))), vec2(0.35)); }

void main() {
    int m = vMat & 127; vec2 uv = vUv.xy, fw = fwidth(uv); vec3 P = vWorld, n = normalize(vNrm), V = normalize(U.cam.xyz - P); if (dot(n, V) < 0.0 && m != 9) n = -n;
    float dist = distance(P, U.cam.xyz); vec2 g = P.xz, gw = fwidth(g); float px = length(gw) * 0.7;
    if (vMat >= 128) { o = vec4(vCol, 1.0); return; }
    if (m == 1 || (m == 10 && vUv.z < 0.5)) {                 // the turf's backing: dark crumb between the blades close by, the pile itself where the blades have ended
        bool park = m == 10; float pl = pile(g, park, px), ao = bodyAO(P, n, -1), vis = sunVis(P, n); vec3 c = turfFar(turfAlbedo(g, park, px), P, vis, ao, pl);
        c *= 1.0 + (vnoise(g * vec2(70.0, 45.0)) - 0.5) * 0.35 * keep(gw, 60.0);
        c *= mix(1.0, mix(0.34, 1.0, smoothstep(U.grass.x * 0.8, U.grass.y * 0.85, dist)), step(0.01, U.grass.z)); o = vec4(screen(finish(c, P)), 1.0); return;
    }
    if (m == 11) {                                            // grass that nobody laid
        vec3 c = lawnFar(lawnAlbedo(g), n, sunVis(P, n), bodyAO(P, n, -1)); c *= 1.0 + (vnoise(g * 38.0) - 0.5) * 0.5 * keep(gw, 38.0) + (vnoise(g * 9.0) - 0.5) * 0.25 * keep(gw, 9.0);
        o = vec4(screen(finish(c, P)), 1.0); return;
    }
    float alpha = 1.0; Surf s; s.alb = lin(vCol); s.n = n; s.rough = 0.6; s.spec = 1.0; s.ao = 1.0; s.wrap = 0.0;
    if (m == 5) {                      // the goal's net: string
        vec2 c = strings(0.5 - abs(fract(uv) - 0.5), vec2(0.055), fw); alpha = mix(max(c.x, c.y), 0.24, smoothstep(0.35, 0.8, max(fw.x, fw.y))); s.rough = 0.8; s.wrap = 0.5;
    } else if (m == 8) {               // the fence: welded wire, further off only a haze
        vec2 c = strings(0.5 - abs(fract(uv) - 0.5), vec2(0.020, 0.034), fw); alpha = mix(max(c.x, c.y), 0.13, smoothstep(0.35, 0.8, max(fw.x, fw.y))); s.rough = 0.35;
    } else if (m == 9) {               // foliage: cards of leaves, lit as if the whole crown were one round thing
        alpha = leafCard(uv, vUv.z, length(fw) * 0.7); s.alb *= (0.62 + 0.55 * smoothstep(0.0, 0.9, length(uv))) * (0.78 + 0.5 * fract(vUv.z * 17.3)); s.alb = mix(s.alb, s.alb * vec3(1.35, 1.12, 0.6), fract(vUv.z * 7.1) * 0.6); s.rough = 0.6; s.spec = 0.18; s.wrap = 0.45;
        s.alb *= 1.0 + 0.9 * pow(max(dot(-V, U.sun.xyz), 0.0), 3.0); s.ao = 0.55 + 0.45 * clamp(n.y * 0.5 + 0.6, 0.0, 1.0);
    } else if (m == 15) { s.spec = 0.0; s.wrap = 0.4; s.ao = 0.6;
    } else if (m == 10) {              // the red court next door: painted asphalt
        vec2 p = g + vec2(0.0, 29.3); s.alb *= 0.86 + 0.28 * fbm(g * 0.5); s.alb *= 1.0 + (vnoise(g * 130.0) - 0.5) * 0.4 * keep(gw, 130.0); s.alb = mix(s.alb, lin(vec3(0.93, 0.74, 0.30)), marks(p, true, px) * 0.92); s.rough = 0.8;
    } else if (m == 2) {               // rubber tiles; on big things far off, windows
        vec2 f = 0.5 - abs(fract(uv) - 0.5); float l = max(aline(f.x, 0.012, fw.x), aline(f.y, 0.012, fw.y)); s.alb *= (0.93 + 0.14 * h21(uv)) * (1.0 - 0.6 * l) * (1.0 + (vnoise(uv * 60.0) - 0.5) * 0.35 * keep(fw, 60.0)); s.rough = 0.75;
    } else if (m == 3) {               // asphalt, concrete, sand, mud
        vec2 q = abs(n.y) > 0.7 ? P.xz : abs(n.x) > 0.7 ? P.zy : P.xy, f = fwidth(q); s.alb *= 0.86 + 0.28 * fbm(q * 0.6); s.alb *= 1.0 + (vnoise(q * 26.0) - 0.5) * 0.10 * keep(f, 26.0) + (vnoise(q * 120.0) - 0.5) * 0.42 * keep(f, 120.0); s.rough = 0.85;
    } else if (m == 4) {               // boards with grain, a dark gap between them
        float h = h01(uint(int(floor(uv.x)) + 500)); s.alb *= 0.78 + 0.40 * h; vec2 q = vec2(uv.x * 9.0 + h * 40.0, uv.y * 0.9 + h * 17.0); q.x += vnoise(q * vec2(0.35, 1.2)) * 2.4;
        s.alb *= 1.0 + (vnoise(q * vec2(2.2, 1.0)) - 0.5) * 0.45 * keep(fw, 20.0); s.alb *= 1.0 - 0.85 * aline(0.5 - abs(fract(uv.x) - 0.5), 0.018, fw.x); s.rough = 0.5;
    } else if (m == 7) {               // bricks
        vec2 b = vec2(uv.x + mod(floor(uv.y), 2.0) * 0.5, uv.y), f = 0.5 - abs(fract(b) - 0.5); float l = max(aline(f.x, 0.022, fw.x), aline(f.y, 0.045, fw.y));
        s.alb *= (0.80 + 0.36 * h21(b)) * (1.0 + (vnoise(uv * vec2(30.0, 15.0)) - 0.5) * 0.3 * keep(fw, 30.0)); s.alb = mix(s.alb, lin(vec3(0.70, 0.68, 0.62)), l * 0.75); s.rough = 0.8;
    } else if (m == 12) {              // boot leather: laces on top, two slanted bars on the sides, a seam before the toes
        float a = uv.x, side = min(abs(a), abs(a - 1.0)), u = uv.y, top = abs(a - 0.25); side = min(side, abs(a - 0.5)); s.rough = 0.30; float w = fw.y;
        float bar = max(aline(u - 0.46 + (side - 0.05) * 0.9, 0.018, w), aline(u - 0.55 + (side - 0.05) * 0.9, 0.018, w)) * (1.0 - smoothstep(0.09, 0.10, side)) * step(a, 0.62); s.alb = mix(s.alb, lin(vec3(0.95, 0.42, 0.12)), bar);
        float lace = aline(abs(fract((u - 0.36) / 0.045) - 0.5) - 0.0, 0.22, w / 0.045) * step(0.36, u) * step(u, 0.585) * (1.0 - smoothstep(0.050, 0.056, top)); s.alb = mix(s.alb, vec3(0.75), lace); s.rough = mix(s.rough, 0.8, lace); s.ao *= 1.0 - 0.5 * aline(u - 0.66 - top * 0.25, 0.004, w) * step(top, 0.24);
    } else if (m == 13) {              // a knitted sock
        s.ao = mix(0.78, 0.55 + 0.45 * (0.5 + 0.5 * cos(uv.x * 6.2832 * 36.0)), keep(fw, 36.0)); s.alb *= s.ao; s.rough = 0.9; s.spec = 0.4; s.wrap = 0.3;
    } else if (m == 14) {              // ice
        s.rough = 0.08 + 0.18 * fbm(g * 1.3); s.alb *= 0.9 + 0.2 * fbm(g * 0.8); s.alb = mix(s.alb * 1.25, s.alb, smoothstep(0.0, 0.012 + px, abs(fbm(g * 1.1 + 9.0) - 0.5)));
    } else s.rough = 0.42;
    if (alpha <= 0.02) discard;
    if (n.y < 0.6 && m != 9 && m != 12 && m != 13 && P.y > -0.01) s.ao *= mix(0.62, 1.0, smoothstep(0.0, 0.55, P.y));      // walls get darker where they meet the ground
    bool mine = m == 12 || m == 13; if (!mine) s.ao *= bodyAO(P, n, -1);      // the boots and socks are inside their own capsules
    float vis = m == 9 ? mix(1.0, mapVis(P, n, false), 0.75) : mapVis(P, n, true) * bodyVis(P, -1, mine);
    o = vec4(screen(finish(light(s, P, vis), P)), alpha);
}
