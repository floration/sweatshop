#version 450
layout(location = 0) in vec3 ip;
layout(location = 1) in vec3 inn;
layout(location = 2) in vec4 ic;
layout(push_constant) uniform PC { mat4 vp; vec4 a; vec4 b; vec4 c; vec4 d; } pc;
layout(location = 0) out vec3 wp;
layout(location = 1) out vec3 nn;
layout(location = 2) out vec4 col;
void main() {
  wp = ip;
  nn = inn;
  col = ic;
  gl_Position = pc.vp * vec4(ip, 1.0);
}
