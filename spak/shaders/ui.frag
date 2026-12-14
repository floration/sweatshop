#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec4 vC;
layout(location = 1) in vec2 vT;
layout(location = 0) out vec4 outC;
void main() {
    if (vT.x < 0.0) { outC = vC; return; }
    float a = texture(fontTex, vT).r;
    outC = vec4(vC.rgb, vC.a * a);
}
