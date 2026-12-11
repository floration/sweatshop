#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(std430,set=0,binding=2) readonly buffer Land { vec4 H[]; };   // height, distance to road, town, forest
layout(location=0) out vec3 rel; layout(location=1) out vec2 wxz; layout(location=2) out vec3 nrm; layout(location=3) out vec3 land;
const int HN = 256; vec4 at(ivec2 c) { c &= HN-1; return H[c.y*HN + c.x]; }
void main() {
    ivec2 g = ivec2(gl_VertexIndex%(HN+1), gl_VertexIndex/(HN+1)) - HN/2, c = ivec2(floor(v.cam.xz/2.0)) + g; vec4 q = at(c); vec3 w = vec3(float(c.x)*2.0, q.x, float(c.y)*2.0);
    nrm = -normalize(vec3(at(c-ivec2(1,0)).x - at(c+ivec2(1,0)).x, 4.0, at(c-ivec2(0,1)).x - at(c+ivec2(0,1)).x)); rel = w - v.cam.xyz; wxz = w.xz; land = q.yzw; gl_Position = v.vp*vec4(rel,1);
}
