#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) out vec3 rel; layout(location=1) out vec2 wxz; layout(location=2) out vec3 nrm;
float hs(ivec2 c) { float h = hAt(c); return tox() ? max(h, 0.0) : h; }   // punchbowl: the acid's flat surface hides whatever ground is under it
void main() {
    ivec2 g = ivec2(gl_VertexIndex % (HN+1), gl_VertexIndex / (HN+1)) - HN/2;
    int side = 2*int(v.sun.w + 0.5) + 1; ivec2 copy = ivec2(gl_InstanceIndex % side, gl_InstanceIndex / side) - side/2;   // without fog: which of the zone's copies this is
    ivec2 c = ivec2(floor(v.cam.xz / CELL)) + g + copy*HN;          // grid follows the eye, heights wrap: no seam anywhere
    vec3 w = vec3(float(c.x)*CELL, hs(c), float(c.y)*CELL);
    nrm = normalize(vec3(hs(c-ivec2(1,0)) - hs(c+ivec2(1,0)), 2.0*CELL, hs(c-ivec2(0,1)) - hs(c+ivec2(0,1))));
    nrm = normalize(vec3(nrm.x, nrm.y, nrm.z + v.env.z * nrm.y));   // the tilt steepens the true slope
    rel = shear(w - v.cam.xyz); wxz = w.xz; gl_Position = proj(rel);
}
