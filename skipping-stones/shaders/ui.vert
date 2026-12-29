#version 460
layout(push_constant) uniform P { vec4 r; } p;
layout(location = 0) in vec2 aP; layout(location = 1) in vec4 aA; layout(location = 2) in vec4 aB; layout(location = 3) in vec4 aC;
layout(location = 0) out vec2 vP; layout(location = 1) flat out vec4 vA; layout(location = 2) flat out vec4 vB; layout(location = 3) out vec4 vC;
void main() { vP = aP; vA = aA; vB = aB; vC = aC; gl_Position = vec4(aP / p.r.xy * 2. - 1., 0., 1.); }
