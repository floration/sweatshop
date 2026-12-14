#version 450
layout(location = 0) in vec2 pos;   // pixels
layout(location = 1) in vec4 col;
layout(location = 0) out vec4 vcol;
layout(push_constant) uniform P { vec2 scr; } p;
void main() {
  vcol = col;
  gl_Position = vec4(pos / p.scr * 2.0 - 1.0, 0.0, 1.0);
}
