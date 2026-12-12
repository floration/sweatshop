#version 450
layout(push_constant) uniform P { vec4 sz; } pc;
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 col;
layout(location = 0) out vec2 tuv;
layout(location = 1) out vec4 c;
void main() {
    tuv = uv.x < 0.0 ? vec2(-1.0) : uv / pc.sz.zw;
    c = col;
    gl_Position = vec4(pos / pc.sz.xy * 2.0 - 1.0, 0.0, 1.0);
}
