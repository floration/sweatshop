#version 450
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 lpos; vec4 lcol; vec4 misc; } pc;
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNrm;
layout(location = 2) in vec4 inCol;
layout(location = 3) in vec2 inUv;
layout(location = 4) in float inMat;
layout(location = 0) out vec4 vc;
layout(location = 1) out vec2 vuv;
layout(location = 2) flat out float vm;
void main() {
  vc = inCol; vuv = inUv; vm = inMat;
  gl_Position = vec4(inPos.x / pc.cam.x * 2.0 - 1.0, inPos.y / pc.cam.y * 2.0 - 1.0, 0.0, 1.0);
}
