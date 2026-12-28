#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
const int CORNER[36] = int[](0, 2, 3, 0, 3, 1, 4, 5, 7, 4, 7, 6, 0, 1, 5, 0, 5, 4, 2, 6, 7, 2, 7, 3, 0, 4, 6, 0, 6, 2, 1, 3, 7, 1, 7, 5);
void main() {
    Box b = pc.boxes.b[pc.idx.i[gl_InstanceIndex]];
    int c = CORNER[gl_VertexIndex];
    vec3 f = vec3(c & 1, c >> 1 & 1, c >> 2 & 1), S = vec3(b.sx, b.sy, b.sz), at = vec3(b.x0, b.y0, b.z0) * VX - FR.cam.xyz, p = f * S;
    if (b.kind == 0u) { p.xz = mix(vec2(4.6), S.xz - 4.6, f.xz); if (b.y0 + b.sy == b.base + b.H && f.y > 0) p.y -= 11.2; } // walls stand further in than the balconies
    vec2 o = mix(sway(b.bld, float(b.y0) * VX), sway(b.bld, float(b.y0 + b.sy) * VX), f.y);
    gl_Position = FR.sm[int(pc.m.x)] * vec4(at + p * VX + vec3(o.x, 0, o.y), 1);
}
