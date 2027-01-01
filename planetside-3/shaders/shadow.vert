#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Inst {
    vec4 x, y, z;
    uint tint, misc, bones, b; // as in mesh.vert
};
layout(set = 0, binding = 1) readonly buffer Insts { Inst inst[]; };
layout(location = 0) in vec3 pos;
layout(location = 1) in vec4 nrm;
layout(location = 2) in vec4 col;
layout(push_constant) uniform Push { float which; } pc;
vec3 at(Inst i, vec3 p) { return i.x.xyz * p.x + i.y.xyz * p.y + i.z.xyz * p.z + vec3(i.x.w, i.y.w, i.z.w); }
void main() {
    Inst i = inst[gl_InstanceIndex];
    vec3 p;
    if (i.bones != 0) {
        uvec3 c = int(nrm.w * 127. + .5) == 100 ? uvec3(col.rgb * 255. + .5) : uvec3(2, 0, 255);
        p = mix(at(inst[i.bones - 1 + c.y], pos), at(inst[i.bones - 1 + c.x], pos), float(c.z) / 255.);
    } else {
        p = at(i, pos);
        if (int(nrm.w * 127. + .5) == 90 && g.fwd.w < 2.5) p += sway(p, pos.y);
    }
    gl_Position = g.sh[int(pc.which)] * vec4(p, 1);
}
