#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Inst {
    vec4 x, y, z; // columns of the turn and the scale, with the place in w
    uint tint, misc, bones, b; // misc: flash, cloaked; bones: where a soldier's thirteen begin, plus one. They are entries of the same list
};
layout(set = 0, binding = 1) readonly buffer Insts { Inst inst[]; };
layout(location = 0) in vec3 pos;
layout(location = 1) in vec4 nrm;
layout(location = 2) in vec4 col;
layout(location = 3) in vec2 uv;
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec4 oC; // w: material
layout(location = 3) out vec3 oM;
layout(location = 4) out vec3 oL;
layout(location = 5) out vec2 oU;
layout(location = 6) flat out uint oK; // a gun's skin
vec3 at(Inst i, vec3 p) { return i.x.xyz * p.x + i.y.xyz * p.y + i.z.xyz * p.z + vec3(i.x.w, i.y.w, i.z.w); }
void main() {
    Inst i = inst[gl_InstanceIndex];
    int mat = int(nrm.w * 127. + .5);
    vec3 n = nrm.xyz;
    vec4 tint = unpackUnorm4x8(i.tint);
    if (i.bones != 0) {
        uvec3 c = mat == 100 ? uvec3(col.rgb * 255. + .5) : uvec3(uint(uv.x * 255. + .5), 0, 255);
        Inst a = inst[i.bones - 1 + c.x], b = inst[i.bones - 1 + c.y];
        float k = float(c.z) / 255.;
        oP = mix(at(b, pos), at(a, pos), k);
        oN = mix(mat3(b.x.xyz, b.y.xyz, b.z.xyz) * n, mat3(a.x.xyz, a.y.xyz, a.z.xyz) * n, k);
    } else {
        oP = at(i, pos);
        oN = i.x.xyz / dot(i.x.xyz, i.x.xyz) * n.x + i.y.xyz / dot(i.y.xyz, i.y.xyz) * n.y + i.z.xyz / dot(i.z.xyz, i.z.xyz) * n.z;
    }
    if (mat == 90 && g.fwd.w < 2.5) oP += sway(oP, pos.y);
    oL = pos;
    oU = uv;
    oK = i.b;
    oC = vec4(mat == 100 ? tint.rgb : col.a > .5 ? col.rgb : col.rgb * tint.rgb, nrm.w);
    oM = vec3(unpackUnorm2x16(i.misc), mat == 100 ? col.a * 255. : abs(col.a - .5) < .35 ? 1. : 0.);
    gl_Position = g.vp * vec4(oP, 1);
}
