#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 ndc;
layout(location = 0) out vec4 o;
void main() {
    vec3 d = normalize(pc.fwd.xyz + pc.right.xyz * ndc.x * pc.right.w - pc.up.xyz * ndc.y * pc.up.w);
    o = vec4(skyColor(d), 1.0);
}
