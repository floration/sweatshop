#version 450
layout(location=0) in vec3 pos;
layout(location=1) in vec3 nrm;
layout(location=2) in vec2 uv;
layout(location=3) in vec4 col;
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; } pc;
layout(location=0) out vec3 wp;
layout(location=1) out vec3 n;
layout(location=2) out vec2 t;
layout(location=3) out vec4 c;
void main() {
    wp = pos; n = nrm; t = uv; c = col;
    gl_Position = pc.vp * vec4(pos, 1.0);
}
