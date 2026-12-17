#version 450
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 lpos; vec4 lcol; vec4 misc; } pc;
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNrm;
layout(location = 2) in vec4 inCol;
layout(location = 3) in vec2 inUv;
layout(location = 4) in float inMat;
layout(location = 0) out vec3 wp;
layout(location = 1) out vec3 wn;
layout(location = 2) out vec4 vc;
layout(location = 3) out vec2 vuv;
layout(location = 4) flat out float vm;
void main() {
  wp = inPos; wn = inNrm; vc = inCol; vuv = inUv; vm = inMat;
  gl_Position = pc.vp * vec4(inPos, 1.0);
}
