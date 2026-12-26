#version 450
layout(location = 0) in vec4 aPU; layout(location = 1) in vec4 aC; layout(location = 2) in vec4 aK;
layout(push_constant) uniform P { vec4 res; } pc;
layout(location = 0) out vec2 uv; layout(location = 1) out vec4 c; layout(location = 2) out vec4 k;
void main() { uv = aPU.zw; c = aC; k = aK; gl_Position = vec4(aPU.xy / pc.res.xy * 2.0 - 1.0, 0, 1); }
