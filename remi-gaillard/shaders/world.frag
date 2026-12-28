#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "light.glsl"
#include "turf.glsl"
#include "leaf.glsl"
#include "town.glsl"
#include "tags.glsl"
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
    if (U.sh.w < -0.5 && P.y < 0.02) discard;      // the floor does not mirror itself
    if (vMat >= 128) { o = vec4(vCol, 1.0); return; }
    if (m == 1 || (m == 10 && vUv.z < 0.5)) {                 // the turf's backing: dark crumb between the blades close by, the pile itself where the blades have ended
        bool park = m == 10; float pl = pile(g, park, px), ao = bodyAO(P, n, -1) * corner(P), vis = sunVis(P, n); vec3 c = turfFar(turfAlbedo(g, park, px), P, vis, ao, pl);
        c *= 1.0 + (vnoise(g * vec2(70.0, 45.0)) - 0.5) * 0.35 * keep(gw, 60.0);
        c *= mix(1.0, mix(0.60, 1.0, smoothstep(0.0, U.grass.y * 0.72, dist)), step(0.01, U.grass.z)); o = vec4(screen(finish(c, P)), 1.0); return;
    }
    if (m == 11) {                                            // grass that nobody laid
        vec3 c = lawnFar(lawnAlbedo(g), P, n, sunVis(P, n), bodyAO(P, n, -1) * corner(P)); c *= 1.0 + (vnoise(g * 38.0) - 0.5) * 0.5 * keep(gw, 38.0) + (vnoise(g * 9.0) - 0.5) * 0.25 * keep(gw, 9.0);
        o = vec4(screen(finish(c, P)), 1.0); return;
    }
    float alpha = 1.0; Surf s; s.alb = lin(vCol); s.n = n; s.rough = 0.6; s.spec = 1.0; s.ao = 1.0; s.wrap = 0.0;
    if (m == 5) {                      // the goal's net: string
        vec2 c = strings(0.5 - abs(fract(uv) - 0.5), vec2(0.040), fw); alpha = mix(max(c.x, c.y), 0.24, smoothstep(0.35, 0.8, max(fw.x, fw.y))); s.rough = 0.8; s.wrap = 0.5;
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
        vec2 q = abs(n.y) > 0.7 ? P.xz : abs(n.x) > 0.7 ? P.zy : P.xy, f = fwidth(q); bool tar = dot(s.alb, vec3(0.333)) < 0.17; vec4 sk = skinAt(q, tar ? 1.0 : 0.0), broad = skinAt(q * 0.21 + 3.0, 0.0); s.alb *= (0.80 + 0.40 * rough5(q * 0.6)) * (tar ? 0.30 + 2.1 * sk.x : 0.30 + 1.4 * sk.x) * (0.76 + 0.48 * broad.x); slope(s, sk.zw * 0.8); s.rough = 0.85; if (under()) wetted(q, n.y, f, P, 1.0, s);
    } else if (m == 4) {               // boards with grain, a dark gap between them
        float h = h01(uint(int(floor(uv.x)) + 500)); s.alb *= 0.78 + 0.40 * h; vec2 q = vec2(uv.x * 9.0 + h * 40.0, uv.y * 0.9 + h * 17.0); q.x += vnoise(q * vec2(0.35, 1.2)) * 2.4;
        s.alb *= 1.0 + (vnoise(q * vec2(2.2, 1.0)) - 0.5) * 0.45 * keep(fw, 20.0); s.alb *= 1.0 - 0.85 * aline(0.5 - abs(fract(uv.x) - 0.5), 0.018, fw.x); s.rough = 0.5;
    } else if (m == 7) {               // bricks
        vec2 b = vec2(uv.x + mod(floor(uv.y), 2.0) * 0.5, uv.y), f = 0.5 - abs(fract(b) - 0.5); float l = max(aline(f.x, 0.022, fw.x), aline(f.y, 0.045, fw.y));
        s.alb *= (0.80 + 0.36 * h21(b)) * (1.0 + (vnoise(uv * vec2(30.0, 15.0)) - 0.5) * 0.3 * keep(fw, 30.0)); s.alb = mix(s.alb, lin(vec3(0.70, 0.68, 0.62)), l * 0.75); s.rough = 0.8;
    } else if (m == 12) {              // spilled orange pop
        float r = length(uv) + (vnoise(uv * 1.9 + vUv.z * 41.0) - 0.5) * 0.55, w = max(length(fw), 0.03); alpha = 1.0 - smoothstep(0.76 - w, 0.76 + w, r); s.alb *= (0.96 + 0.10 * smoothstep(0.20, 0.76, r)) * (0.9 + 0.2 * vnoise(g * 90.0)); s.rough = 0.07;
    } else if (m == 13) {              // painted pipe: smooth, with some dirt from the grass low down
        float low = 1.0 - smoothstep(0.03, 0.45, P.y), d = vnoise(vec2(P.x + P.z, P.y) * vec2(60.0, 9.0)); s.alb = mix(s.alb, s.alb * vec3(0.72, 0.70, 0.55), low * smoothstep(0.35, 0.75, d) * 0.8); s.rough = 0.26 + 0.25 * low;
    } else if (m == 14) {              // ice
        s.rough = 0.08 + 0.18 * fbm(g * 1.3); s.alb *= 0.9 + 0.2 * fbm(g * 0.8); s.alb = mix(s.alb * 1.25, s.alb, smoothstep(0.0, 0.012 + px, abs(fbm(g * 1.1 + 9.0) - 0.5)));
    } else if (m >= 16) {              // houses, courts and streets: town.glsl
        vec2 q = abs(vNrm.y) > 0.7 * length(vNrm) ? P.xz : vec2(dot(P, normalize(vec3(-vNrm.z, 0.0, vNrm.x))), P.y), f = fwidth(q);
        if (m == 16) court(g, px, gw, s); else if (m == 24) clay(uv, g, px, gw, s); else if (m == 18) blocks(q, f, s); else if (m == 19) plaster(q, f, s); else if (m == 22) painted(q, f, s); else if (m == 23) alpha = mural(vUv, vCol, fw, s); else if (m == 35) panes(uv, vUv.z, fw, P, s);
        else if (m == 25) { vec3 T = dFdx(P) * dFdy(uv.y) - dFdy(P) * dFdx(uv.y); tiles(uv, fw, dot(T, T) > 1e-20 ? normalize(T) : vec3(1.0, 0.0, 0.0), P, s); }
        else if (m == 20) { vec3 T = dFdx(P) * dFdy(uv.y) - dFdy(P) * dFdx(uv.y); zinc(uv, fw, dot(T, T) > 1e-20 ? normalize(T) : vec3(1.0, 0.0, 0.0), P, s); }
        else if (m == 17) { vec2 c = vec2(uv.x + uv.y, uv.x - uv.y), w = fwidth(c); c = strings(0.5 - abs(fract(c) - 0.5), vec2(0.040), w); alpha = mix(max(c.x, c.y), 0.12, smoothstep(0.35, 0.8, max(w.x, w.y))); s.rough = 0.4; }      // chain link
        else if (m == 26) { vec2 c = strings(0.5 - abs(fract(uv) - 0.5), vec2(0.045), fw); alpha = mix(max(c.x, c.y), 0.16, smoothstep(0.35, 0.8, max(fw.x, fw.y))); s.rough = 0.8; s.wrap = 0.4; }      // a net to catch balls
        else if (m == 21) { s.rough = 0.05; s.spec = 1.5; s.alb *= 0.35 + 0.5 * vnoise(vec2(q.x * 1.1, floor(q.y * 0.4))); }      // windows
        else if (m == 27) { s.rough = 0.95; s.spec = 0.25; s.wrap = 0.35; }      // cloth, cables, rubber
        else if (m == 28) { s.alb *= 0.90 + 0.18 * fbm(q * 0.35); s.alb *= 1.0 - 0.10 * smoothstep(0.55, 0.9, vnoise(vec2(q.x * 2.5, q.y * 0.25))); vec4 sk = skinAt(q, 2.0); s.alb *= mix(1.0, sk.x * 2.0, 0.40); slope(s, sk.zw * 0.4); s.rough = 0.85; s.spec = 0.5; }      // clean plaster
        else if (m == 30) poured(q, f, s); else if (m == 31) { slab(q, abs(n.y), f, P, s); wetted(q, n.y, f, P, 1.0, s); }      // the underpass
        else if (m == 32) { s.alb *= 0.86 + 0.24 * rough5(q * 0.5); s.alb *= 1.0 - 0.10 * smoothstep(0.50, 0.85, vnoise(vec2(q.x * 2.1, q.y * 0.22)) * 0.6 + vnoise(vec2(q.x * 7.0, q.y * 0.4)) * 0.4); vec4 sk = skinAt(q, 2.0), broad = skinAt(q * 0.23 + 2.0, 2.0); s.alb *= (0.30 + 1.45 * sk.x) * (0.80 + 0.42 * broad.x); slope(s, sk.zw * 1.1); s.rough = 0.9; s.spec = 0.4; }      // roughcast
        else if (m == 33) { float t, a = grains(q, 0.045, px, t), b = grains(TURN * q + 3.0, 0.028, px, t); s.alb *= (0.55 + 0.75 * rough5(q * 2.2)) * (1.0 + 0.9 * a * t - 0.45 * b) * (1.0 + (vnoise(q * vec2(24.0, 60.0)) - 0.5) * 0.8 * keep(f, 45.0)); s.rough = 0.95; s.spec = 0.25; }      // bark mulch
        else if (m == 34) { vec4 sk = skinAt(q, 1.0), broad = skinAt(q * 0.21 + 3.0, 0.0); s.alb *= (0.74 + 0.46 * rough5(q * 0.4 + 7.0)) * (0.90 + 0.20 * rough5(q * 3.0)) * (0.76 + 0.48 * broad.x); vec2 c = floor(q / vec2(4.7, 5.9)), z = (vec2(h21(c + 0.5), h21(c + 9.5)) * 0.4 + 0.2) * vec2(2.2, 1.5) + 0.3, e = abs(q - (c + 0.5) * vec2(4.7, 5.9) - (vec2(h21(c + 3.5), h21(c + 5.5)) - 0.5) * 1.6 + 0.03 * vec2(vnoise(q * 5.0), vnoise(q * 5.0 + 9.0))) - z; float se = max(e.x, e.y), pt = step(0.62, h21(c + 21.5)); s.alb *= 1.0 - 0.20 * pt * smoothstep(0.03 + px, -0.03, se + 0.04 * (sk.y - 0.5)); s.alb *= 0.28 + 2.2 * sk.x; slope(s, sk.zw * 0.9); s.rough = 0.84; s.spec = 0.6; }      // asphalt, patched

        else { s.rough = 0.16; s.spec = 1.2; }      // car paint
    } else s.rough = 0.42;
    if (alpha <= 0.02) discard;
    if (n.y < 0.6 && m != 9 && P.y > -0.01) s.ao *= mix(0.62, 1.0, smoothstep(0.0, 0.55, P.y));      // walls get darker where they meet the ground
    s.ao *= bodyAO(P, n, -1);
    float vis = m == 9 ? mix(1.0, mapVis(P, n, false), 0.75) : mapVis(P, n, true) * bodyVis(P, -1);
    o = vec4(screen(finish(light(s, P, vis), P)), alpha);
}
