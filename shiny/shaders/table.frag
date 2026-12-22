#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "optics.glsl"
#include "table.glsl"
// The paper, the card and the balls: light straight from the lamp, with this frame's photons from the stone added on top
layout(set = 1, binding = 2) uniform sampler2D prev;
layout(set = 1, binding = 3) uniform sampler2D photons;
layout(push_constant) uniform PC { float weight, rays, seed, pad; } pc;
layout(location = 0) out vec4 o;
vec3 mirror(vec3 X, vec3 N, vec3 d, vec3 P, bool stone, bool direct) {   // the steel ball
    vec3 r = reflect(d, N), Y = X + N * 1e-3, k = vec3(.62, .61, .59); k = mix(k, vec3(1), pow(1. - max(dot(r, N), 0.), 5.)); if (stone && q.sell.x != 0. && stoneAt(Y, r)) k *= .55 * exp(-1.2 * q.ab.xyz); Hit h = things(Y, r);
    if (h.id == T_NONE) { if (!direct) return vec3(0); vec3 c = vec3(0); setLam(620.); c.r = .35 * room(r, -d) + lampDisc(r); setLam(540.); c.g = .35 * room(r, -d) + lampDisc(r); setLam(455.); c.b = .35 * room(r, -d) + lampDisc(r); return k * min(c, vec3(60)); }
    Y += r * h.t; vec2 n; if (pc.weight < 1. && onScreen(Y, h.n, n)) return k * max(texelFetch(prev, ivec2((n * .5 + .5) * u.misc.yz), 0).rgb, 0.); return k * lit(h.id, Y, h.n, P, stone, direct);
}
void main() {
    loadStone(); loadLamp(); ivec2 px = ivec2(gl_FragCoord.xy); seed(uint(px.x) * 1973u + uint(px.y) * 9277u + uint(pc.seed) * 26699u); int view = gl_FragCoord.x < u.tab.z ? 1 : int(u.tab.y + .5); bool stone = view != 1, direct = view != 2; int N = clamp(int(pc.rays) / 4, 3, 12); vec3 sum = vec3(0); float matte = 0.;
    for (int i = 0; i < N; i++) {
        vec2 f = (vec2(px) + vec2(rnd(), rnd())) / u.misc.yz; vec3 d = normalize(u.camF.xyz + u.camR.xyz * ((2. * f.x - 1.) * u.camR.w) + u.camU.xyz * ((1. - 2. * f.y) * u.camU.w)); Hit h = things(u.cam.xyz, d); if (h.id == T_NONE) continue; vec3 X = u.cam.xyz + d * h.t, P = lampPoint(vec2(rnd(), rnd()));
        if (h.id == T_STEEL) sum += mirror(X, h.n, d, P, stone, direct); else sum += lit(h.id, X, h.n, P, stone, direct);
    }
    sum /= float(N); if (stone) sum += texelFetch(photons, px, 0).rgb; if (any(isnan(sum)) || any(isinf(sum))) sum = vec3(0); vec4 c = vec4(sum, 1.); o = pc.weight >= 1. ? c : mix(texelFetch(prev, px, 0), c, pc.weight);
}
