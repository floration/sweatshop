#version 450
// Shared by the world, effects and view model pipelines: positions are in world space (Quake units, z up).
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(location = 0) in vec3 inP;
layout(location = 1) in vec3 inN;
layout(location = 2) in vec4 inC;
layout(location = 3) in vec2 inUV;
layout(location = 0) out vec3 vP;
layout(location = 1) out vec3 vN;
layout(location = 2) out vec4 vC;
layout(location = 3) out vec2 vUV;
void main() {
  vP = inP; vN = inN; vC = inC; vUV = inUV;
  gl_Position = pc.vp * vec4(inP, 1.0);
}
