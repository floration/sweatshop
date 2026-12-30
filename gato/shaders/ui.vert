#version 450
layout(push_constant) uniform PC { vec4 p; vec4 q; };
layout(location = 0) in vec2 pos; layout(location = 1) in vec2 uvIn; layout(location = 2) in vec4 col; layout(location = 3) in vec4 box; layout(location = 4) in uint ty;
layout(location = 0) out vec2 uv; layout(location = 1) out vec4 c; layout(location = 2) flat out vec4 b; layout(location = 3) flat out uint t;
void main() { uv = uvIn; c = col; b = box; t = ty; gl_Position = vec4(pos / p.xy * 2. - 1., 0, 1); }
