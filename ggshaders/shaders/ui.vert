#version 450
layout(push_constant) uniform P { vec4 res; } p;
layout(location=0) in vec2 pos;
layout(location=1) in vec3 uvm;
layout(location=2) in vec4 col;
layout(location=0) out vec3 uv;
layout(location=1) out vec4 c;
void main() {
    c = col;
    uv = uvm;
    gl_Position = vec4(pos/p.res.xy*2.0-1.0, 0, 1);
}
