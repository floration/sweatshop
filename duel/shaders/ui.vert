#version 450
// Screen-space 2D: positions in pixels, misc.xy = framebuffer size.
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(location = 0) in vec3 inP;
layout(location = 1) in vec3 inN;
layout(location = 2) in vec4 inC;
layout(location = 3) in vec2 inUV;
layout(location = 0) out vec4 vC;
layout(location = 1) out vec2 vUV;
void main() {
  vC = inC; vUV = inUV;
  gl_Position = vec4(inP.xy / pc.misc.xy * 2.0 - 1.0, 0.0, 1.0);
}
