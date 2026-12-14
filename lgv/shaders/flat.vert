#version 450
// Flat-coloured vertices: w = 0 HUD pixels, w = 1 world position, w = 2 already in NDC.
layout(location = 0) in vec4 pos;
layout(location = 1) in vec4 col;
layout(location = 0) out vec4 vcol;
layout(std140, set = 0, binding = 0) uniform U {
  vec4 eye, rt, up, fw;
  vec4 proj;    // x 1/(tan*aspect), y 1/tan, z 2/W, w 2/H
  vec4 cyl[8];
} u;
void main() {
  vcol = col;
  if (pos.w < 0.5) gl_Position = vec4(pos.x * u.proj.z - 1.0, pos.y * u.proj.w - 1.0, 0.0, 1.0);
  else if (pos.w > 1.5) gl_Position = vec4(pos.xy, 0.0, 1.0);
  else {
    vec3 d = pos.xyz - u.eye.xyz;
    gl_Position = vec4(dot(d, u.rt.xyz) * u.proj.x, -dot(d, u.up.xyz) * u.proj.y, 0.02, dot(d, u.fw.xyz));
  }
}
