#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// a cube blown up into a sphere, then pushed in along the seams by the height map
layout(push_constant) uniform PC { vec4 pos; vec4 q; vec4 sq; vec4 col; } pc;      // pos: middle, radius. q: which way it is turned. sq: where it is squeezed from, how much. col: leather tint, number + 16 * view
layout(set = 0, binding = 8) uniform samplerCube ballH;
layout(constant_id = 0) const int N = 48;
layout(location = 0) out vec3 vDir;
layout(location = 1) out vec3 vPos;
vec3 rot(vec4 q, vec3 v) { return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + q.w * v); }
void main() {
    int quad = gl_VertexIndex / 6, k = gl_VertexIndex % 6, f = quad / (N * N), c = quad % (N * N); vec2 o = vec2(k == 1 || k == 2 || k == 4, k == 2 || k == 4 || k == 5), p = tan(((vec2(c % N, c / N) + o) / float(N) * 2.0 - 1.0) * 0.7853982);
    vec3 d = normalize(f == 0 ? vec3(1.0, p) : f == 1 ? vec3(-1.0, p) : f == 2 ? vec3(p.x, 1.0, p.y) : f == 3 ? vec3(p.x, -1.0, p.y) : f == 4 ? vec3(p, 1.0) : vec3(p, -1.0));
    vec3 e = rot(pc.q, d) * (1.0 + (textureLod(ballH, d, 1.0).r - 0.5) * 0.1); float a = dot(e, pc.sq.xyz); e = (e - pc.sq.xyz * a) * (1.0 + pc.sq.w * 0.45) + pc.sq.xyz * (a * (1.0 - pc.sq.w * 0.8));
    vDir = d; vPos = pc.pos.xyz + e * pc.pos.w; gl_Position = U.vp * vec4(vPos, 1.0);
}
