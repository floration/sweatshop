#version 450
// Every 2D shape is a quad (or triangle) in screen pixels; the fragment shader turns it into an anti-aliased SDF.
layout(location = 0) in vec2 p;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 c;
layout(location = 3) in vec4 prm;
layout(push_constant) uniform P { vec4 res; } pc;
layout(location = 0) out vec2 ouv;
layout(location = 1) out vec4 oc;
layout(location = 2) flat out vec4 oprm;
void main() {
  ouv = uv; oc = c; oprm = prm;
  gl_Position = vec4(p / pc.res.xy * 2.0 - 1.0, 0.0, 1.0);
}
