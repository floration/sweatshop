#version 450
// Screen-space sprites: positions are in 640x360 pixels, uv in atlas space.
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 col;
layout(location = 3) in float mode;
layout(push_constant) uniform PC { vec2 scr; } pc;
layout(location = 0) out vec2 vuv;
layout(location = 1) out vec4 vcol;
layout(location = 2) flat out float vmode;
void main() {
  vuv = uv;
  vcol = col;
  vmode = mode;
  gl_Position = vec4(pos / pc.scr * 2.0 - 1.0, 0.0, 1.0);
}
