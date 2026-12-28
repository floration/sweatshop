#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#define NO_CORNERS
#include "light.glsl"
#include "turf.glsl"
// The blades of touch-grass: one instance is one blade, built here from nothing. The ground is cut into square tiles, blade i of a
// tile sits at point i of the R2 sequence, so any first N of them are spread evenly: further off a tile draws fewer, and they get
// wider so the pile stays closed. Changed for a pitch: short, dense and cut flat, two kinds of green fiber over curly thatch, a
// little chance in where each stands (the bare sequence is a lattice, which showed as dark smudges further off), a lean that follows the rolls the turf was laid in, white fibers where the lines are, and light worked out here once per point.
layout(push_constant) uniform PC { vec4 tile; vec4 rect; vec4 k; } pc;      // tile: x0, z0, number, blades in a full tile. rect: where it may grow. k: height, rise per meter along x, kind (0 yard turf, 1 park turf, 2 lawn), segments
layout(location = 0) out vec2 vUv;
layout(location = 1) out vec3 vCol;
layout(location = 2) out vec3 vShine;
layout(location = 3) flat out float vLayer;
layout(location = 4) out vec3 vPos;
const float TILE = 2.0;

void main() {
    gl_Position = vec4(0.0, 0.0, -2.0, 1.0); vUv = vec2(0.0); vCol = vec3(0.0); vShine = vec3(0.0); vPos = vec3(0.0); vLayer = 0.0;
    uint i = uint(gl_InstanceIndex), ti = uint(pc.tile.z), seed = pcg(ti * 9781u + 17u); uvec2 q = uvec2(i) * uvec2(3242174889u, 2447445413u) + uvec2(seed, pcg(seed)); uint id = ti * 65536u + i;
    vec2 xz = pc.tile.xy + (vec2(q) * (1.0 / 4294967296.0) + (vec2(h01(id * 5u + 3u), h01(id * 5u + 4u)) - 0.5) * 0.9 / sqrt(float(i) + 1.0)) * TILE; if (xz.x < pc.rect.x || xz.y < pc.rect.y || xz.x > pc.rect.z || xz.y > pc.rect.w) return;
    vec3 root = vec3(xz.x, pc.k.x + pc.k.y * (xz.x - pc.rect.x), xz.y); float d = distance(root, U.cam.xyz), ld = U.grass.x, thin = 1.0 + d * d / (ld * ld), near = 1.25 / thin, rank = (float(i) + 0.5) / pc.tile.w; if (rank > near) return;
    // near and wide are one smooth curve from the eye to the far end: anything that starts at some distance shows as a ring around the player
    bool lawn = pc.k.z > 1.5, park = pc.k.z > 0.5; float grow = (1.0 - smoothstep(near * 0.65, near, rank)) * (1.0 - smoothstep(U.grass.y * 0.72, U.grass.y, d)); if (grow < 0.02) return;
    float a = h01(id * 4u), b = h01(id * 4u + 1u), c = h01(id * 4u + 2u), e = h01(id * 4u + 3u), wide = sqrt(thin);
    bool thatch = !lawn && c > 0.86; float ang = a * 6.2831853; vec3 fd = vec3(sin(ang), 0.0, cos(ang)), rd = vec3(cos(ang), 0.0, -sin(ang));
    float len = (lawn ? 0.085 * (0.55 + 0.9 * b) : 0.031 * (0.90 + 0.20 * b)) * (thatch ? 0.62 : 1.0) * grow * U.grass.w, w = (lawn ? 0.0062 : 0.0036) * wide, pl = pile(xz, park, 0.03);
    // which way the tip goes: its own lean, the pile's, wind on the lawn, and away from boots and balls
    vec3 D = fd * ((e * 2.0 - 1.0) * (thatch ? 0.95 : lawn ? 0.55 : 0.36));
    if (lawn) { float t = U.cam.w; D.xz += vec2(0.7, 0.35) * (0.10 + 0.12 * sin(dot(xz, vec2(0.9, 0.5)) - t * 1.7 + a) + 0.03 * sin(t * 6.0 + b * 40.0)); } else D.z += pl * 0.30;
    for (int p = 0; p < 8; p++) { vec4 s = U.press[p]; if (s.w <= 0.0) continue; vec3 v = root - s.xyz; float h = -v.y - s.w, r = s.w * 0.95 + 0.015, l = length(v.xz); if (h > len || l > r) continue; vec2 nv = l > 1e-4 ? v.xz / l : vec2(1.0, 0.0); D.xz += nv * (1.5 - l / r) * 1.5 * (1.0 - smoothstep(0.0, len, h)); }
    float dl = length(D); if (dl > 0.93) D *= 0.93 / dl; D *= len; float hv = sqrt(max(len * len - dot(D, D) * 0.75, 0.03 * len * len));
    float side = float(gl_VertexIndex & 1), s = float(gl_VertexIndex >> 1) / pc.k.w; float straight = smoothstep(0.0, 6.0, d); vec3 T = normalize(vec3(0.0, hv, 0.0) + D * mix(2.0 * s, 1.0, straight));      // unbent by 6 m, where a blade is only one piece any more (drawGrass)
    // far away a blade is a fleck: turn it to the eye so it never thins out to a line
    // the short way round: a blade is the same from behind, and those that had to turn past their edge all did it at one distance, a ring
    vec3 V = normalize(U.cam.xyz - root), face = normalize(cross(V, vec3(0, 1, 0))); if (dot(rd, face) < 0.0) rd = -rd; vec3 across = normalize(mix(rd, normalize(face + rd * 0.3), smoothstep(0.5, 12.0, d)));
    vec3 pos = root + vec3(0.0, hv * s, 0.0) + D * mix(s * s, s, straight) + across * ((side - 0.5) * w);
    vec3 n = normalize(cross(across, T)); if (dot(n, V) < 0.0) n = -n; vec3 N = normalize(n * 0.75 + vec3(0.0, 1.0, 0.0)), L = U.sun.xyz, up = normalize(vec3(-pc.k.y, 1.0, 0.0));
    float vis = mapVis(root + up * len, up, false) * bodyVis(root + up * len * 0.6, -1), ao = bodyAO(root, up, -1), tip = lawn ? 0.30 + 0.80 * s : mix(0.52, 1.12, s);      // straight, so a blade of one piece looks like one of three
    vec3 alb, far;
    if (lawn) { vec3 g = lawnAlbedo(xz); alb = g * (0.75 + 0.6 * c) * mix(vec3(1.0), vec3(1.25, 1.05, 0.7), e); far = lawnFar(g, root, up, vis, ao); }
    else {
        bool white = marks(xz, park, 0.004) > 0.5; alb = white ? PAINT * (0.88 + 0.2 * b) : thatch ? THATCH * (0.6 + 0.6 * b) : (fract(c * 7.0) > 0.55 ? FIBER_B : FIBER_A) * (0.82 + 0.36 * e);
        alb *= 0.90 + 0.20 * fbm(xz * 0.35); far = turfFar(turfAlbedo(xz, park, 0.004), root, vis, ao, pl);
    }
    float through = pow(max(dot(-V, L), 0.0), 3.0) * 0.5; vec3 lit = alb * (U.sunCol.rgb * vis * (max(dot(N, L), 0.0) * 0.95 + 0.12 + through) + ambientAt(openAt(root + vec3(0.0, U.volA.w, 0.0)), N) * ao) * tip * (lawn ? 1.0 : pileShade(V, pl) * mix(1.14, 0.90, smoothstep(0.0, 10.0, d)));      // from above you see down between the blades, from the side only their tips: evened out
    float m = smoothstep(0.0, U.grass.y * 0.8, d); vCol = mix(lit, far, m);
    vec3 H = normalize(L + V); float th = dot(T, H), shine = pow(max(1.0 - th * th, 0.0), 28.0) * (lawn ? 0.05 : 0.13) * vis * s * smoothstep(-0.1, 0.4, dot(N, L)); vShine = (U.sunCol.rgb * shine + around(reflect(-V, N), 0.6) * 0.030 * s * ao) * (1.0 - m) * (thatch ? 0.3 : 1.0);
    vUv = vec2(side, 1.0 - s * (lawn ? 0.97 : 0.62)); vLayer = floor(c * 2.999); vPos = pos; gl_Position = U.vp * vec4(pos, 1.0);
}
