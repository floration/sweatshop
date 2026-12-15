#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "boxi.glsl"
void main() {
    vec3 L, nl, h; int face; boxCorner(L, nl, face, h);
    gl_Position = v.shadow * vec4(ic.xyz + boxRot() * L, 1.0);
}
