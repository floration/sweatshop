#version 460
layout(location = 0) in vec2 p; layout(location = 1) in vec2 uv; layout(location = 2) in vec4 c; layout(location = 3) in vec3 k;
layout(location = 0) out vec2 u; layout(location = 1) out vec4 col; layout(location = 2) flat out vec3 q;
layout(push_constant) uniform Push { vec4 a; vec4 b; vec4 cc; vec4 d; };
void main() { u = uv; col = c; q = k; gl_Position = vec4(p / a.xy * 2.0 - 1.0, 0, 1); }
