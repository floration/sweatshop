#version 450
layout(push_constant) uniform PC { vec4 res; } pc;
layout(location = 0) in vec2 inP;
layout(location = 1) in vec2 inUV;
layout(location = 2) in vec4 inC;
layout(location = 3) in uvec4 inM;
layout(location = 0) out vec2 vUV;
layout(location = 1) out vec4 vC;
layout(location = 2) flat out uvec4 vM;
void main() {
    gl_Position = vec4(inP / pc.res.xy * 2.0 - 1.0, 0.0, 1.0);
    vUV = inUV; vC = inC; vM = inM;
}
