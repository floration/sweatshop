#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 P; layout(location = 1) in vec3 Ni; layout(location = 2) in vec3 C; layout(location = 3) flat in uvec2 M; layout(location = 4) flat in vec3 A; layout(location = 0) out vec4 o;
float seam(float x, float w) { float f = abs(fract(x) - .5), e = fwidth(x); return smoothstep(.5 - w - e, .5 - w * .35, f) * min(1., w * 2.5 / max(e, 1e-5)); }
vec3 along(vec3 v, float a, float b) { float t = dot(v, A); return (v - A * t) * a + A * t * b; }
void main() {
    vec3 N = normalize(Ni), c = C; float px = length(fwidth(P)) * 13., rough = .36, coat = .55, ao = openSky(P, N), bump = .0006; uint m = M.x; vec3 s = vec3(float(M.y) * 1.37, float(M.y) * .73, float(M.y) * 2.11); vec2 g = vec2(.95, .5);
    if (m == 4u) {   // lawn: green planks, the road and sidewalk are cut into it
        float d = dot(P.xz, P.xz) < 4.6 ? 9. : sdRoad(P.xz); if (d < .02) discard; float walk = smoothstep(.0, 1., (1.55 - d) / fwidth(d) + .5) * step(P.y, .2); vec2 u = P.xz; float row = floor(u.y / 1.35); g = grain(vec3(u.x * .9 + row * 5.3, row * 3.1, u.y * 11.), px); float e = seam(u.y / 1.35, .008);
        c = mix(c * mix(.94, 1.06, h1(ivec3(row, 3, 7))), c * .42, e * .8) * g.x; float n = vn(P * vec3(2.2, 2.2, 60.) + 3.); c *= 1. + (n - .5) * .10 * smoothstep(1.4, .3, px);
        if (walk > 0.) { float al = P.z < -9.5 ? P.z : atan(P.x, -P.z) * 10.8; float id = floor(al / 1.5); vec2 g2 = grain(vec3(d * 10., id * 3.7, al * 1.1), px); vec3 w = vec3(.84, .73, .54) * mix(.95, 1.03, h1(ivec3(id, 9, 1))) * g2.x; w *= 1. - .5 * seam(al / 1.5, .008); w *= 1. - .5 * smoothstep(.03, .0, abs(d - 1.55)); c = mix(c, w, walk); g = mix(g, g2, walk); }
        else c *= 1. - .30 * smoothstep(.10, .0, d - 1.55) * step(P.y, .2);
    } else if (m == 5u) {   // road: gray painted planks across, a dashed line
        float d = sdRoad(P.xz); if (d > .3) discard; float al = P.z / 2.2; g = grain(vec3(P.x * .9, floor(al) * 4.1, P.z * 11.), px); g.x = mix(1., g.x, .55); bump = .0002; float n = vn(P * vec3(2.6, 1., 70.) + 9.); c *= g.x * mix(.95, 1.04, h1(ivec3(floor(al), 5, 2))) * (1. + (n - .5) * .09 * smoothstep(1.4, .3, px)); c *= 1. - .45 * seam(al, .004);
        if (P.z < -12.5) { float l = smoothstep(.0, 1., (.07 - abs(P.x)) / fwidth(P.x) + .5) * smoothstep(.0, 1., (.8 - abs(mod(P.z, 3.2) - 1.6)) / fwidth(P.z) + .5); c = mix(c, vec3(.84, .73, .52) * g.x, l); } c *= mix(.78, 1., smoothstep(.0, .30, -d)); coat = .30; rough = .5;
    } else if (m <= 2u) { g = grain(along(P, 13., 1.1) + s, px); c *= g.x; }
    else if (m == 3u) { coat = .8; rough = .28; }
    else if (m == 6u) { coat = 1.6; rough = .2; float st = P.x + P.y * 1.3 + P.z; c *= .85 + .30 * smoothstep(.45, .55, fract(st * .55 + .2)) + .10 * smoothstep(.8, .82, fract(st * .55)); }
    else if (m == 7u) { g = grain(along(P, 11., 1.5) + s, px); c *= mix(1., g.x, .7); coat = .9; float ch = vn(P * 21. + s); c = mix(c, vec3(.69, .42, .17), smoothstep(.925, .935, ch) * smoothstep(1., .3, px) * .8); }
    else if (m == 8u) { vec2 q = P.xz * 7.; float t = V.misc.x; vec2 w = vec2(vn(vec3(q, t * .7)) - .5, vn(vec3(q + 40., t * .7)) - .5); N = normalize(N + vec3(w.x, 0, w.y) * .22); coat = 1.8; rough = .15; }
    else if (m == 9u) { float n = vn(P * 90.); c *= .93 + .14 * n * smoothstep(3., .4, px); coat = .05; rough = .8; }
    // the grain is carved a little, so the varnish breaks along it
    if (m != 3u && m != 6u && m < 8u) { vec3 dx = dFdx(P), dy = dFdy(P); float hx = dFdx(g.y), hy = dFdy(g.y); vec3 r1 = cross(dy, N), r2 = cross(N, dx); float dt = dot(dx, r1); vec3 gd = sign(dt) * (hx * r1 + hy * r2); N = normalize(abs(dt) * N - gd * bump * smoothstep(1.2, .2, px)); }
    o = vec4(haze(shade(P, N, c, rough, coat, ao), P), 1);
}
