#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// One box of a building, at most 64 m of it. It leans: its top is off by another bit than its bottom. Inside, everything is counted in
// voxels from its corner, and the ray leans along, so the voxels in there never notice.
layout(location = 0) out vec3 vL;
layout(location = 1) flat out vec3 vC;
layout(location = 2) flat out uint vI;
layout(location = 3) out vec3 vW;
const int CORNER[36] = int[](0, 2, 3, 0, 3, 1, 4, 5, 7, 4, 7, 6, 0, 1, 5, 0, 5, 4, 2, 6, 7, 2, 7, 3, 0, 4, 6, 0, 6, 2, 1, 3, 7, 1, 7, 5);
void main() {
    vI = pc.idx.i[gl_InstanceIndex];
    Box b = pc.boxes.b[vI];
    int c = CORNER[gl_VertexIndex];
    vec3 f = vec3(c & 1, c >> 1 & 1, c >> 2 & 1), S = vec3(b.sx, b.sy, b.sz), at = vec3(b.x0, b.y0, b.z0) * VX - FR.cam.xyz;
    vec2 o0 = sway(b.bld, float(b.y0) * VX), o1 = sway(b.bld, float(b.y0 + b.sy) * VX);
    vL = f * S;
    vec2 o = mix(o0, o1, f.y);
    vW = at + vL * VX + vec3(o.x, 0, o.y);
    float y = -at.y / VX;
    vC = vec3(0, y, 0);
    vC.xz = (-at.xz - o0 - (o1 - o0) * (y / S.y)) / VX;
    gl_Position = FR.vp * vec4(vW, 1);
}
