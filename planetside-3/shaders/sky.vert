#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) out vec3 oD;
void main() {
    vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2) * 2. - 1.;
    oD = g.fwd.xyz + g.right.xyz * p.x * g.right.w - g.up.xyz * p.y * g.up.w;
    gl_Position = vec4(p, 0, 1); // depth 0 is the far end
}
